/*
 * Copyright (c) 2017 rxi
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <math32.h>

#include "microtar.h"

/*
 * Test if 32-bit number is zero
 */
#define IS_ZERO(n)  !((n).low || (n).high)

typedef struct {
  char name[100];
  char mode[8];
  char owner[8];
  char group[8];
  char size[12];
  char mtime[12];
  char checksum[8];
  char type;
  /* +1 byte for alignment */
  char linkname[100];
  char _padding[254];
} mtar_raw_header_t;

char block[TAR_BLOCK_SZ];

mtar_raw_header_t rh;
/*
 * Round n up to next 512 value
 */
static uint32_t round_up(uint32_t n) {
  static uint32_t result;
  uint32_t mod;
  uint32_t incr;

  /* Calculate n + (512 - n % 512) % 512 */
  incr = u32_from_uint(512);

  divu32(n, incr, &mod);
  result = subu32(incr, mod);
  divu32(result, incr, &mod);
  result = addu32(n, mod);
  return result;
}

/*
 * print unsigned 32-bit number as 12 char octal string
 *
 */
void prt_u32_octal(char *buf, uint32_t n) {
  char *p = buf;
  int  len;
  /* move pointer to end of buffer */
  p += 12;
  /* write terminating null */
  *--p = 0;

  do {
    /* convert 3 bits to octal digit */
    *--p = (n.low & 0x0007) + '0';
    /* shift number one octal value (3 bits) */
    n = shru32(n, 3);
    /* continue until all bits are done */
  } while(n.high || n.low);

  /* get length of octal string + terminating null */
  len = strlen(p) + 1;

  /* if buffer not filled, move string to front */
  if (len < 12) {
    memmove(buf, p, len);
  }
}

static unsigned checksum(const mtar_raw_header_t* rh) {
  unsigned i;
  unsigned char *p = (unsigned char*) rh;
  unsigned res = 256;
  int hdr_chksum_off = offsetof(mtar_raw_header_t, checksum);
  int hdr_type_off   = offsetof(mtar_raw_header_t, type);

  for (i = 0; i < hdr_chksum_off; i++) {
    res += p[i];
  }
  for (i = hdr_type_off; i < sizeof(*rh); i++) {
    res += p[i];
  }
  return res;
}

static int file_write(mtar_t *tar, const void *data, unsigned size) {
  /* need to write in blocks until size is exhausted */
  unsigned res = fwrite(data, 1, size, tar->stream);
  return (res == size) ? MTAR_ESUCCESS : MTAR_EWRITEFAIL;
}

static int file_read(mtar_t *tar, void *data, unsigned size) {
  unsigned res = fread(data, 1, size, tar->stream);
  return (res == size) ? MTAR_ESUCCESS : MTAR_EREADFAIL;
}

static int file_seek(mtar_t *tar, pos_t offset) {
  int res = fseek32(tar->stream, offset, SEEK_SET);
  return (res == 0) ? MTAR_ESUCCESS : MTAR_ESEEKFAIL;
}

static int tread(mtar_t *tar, void *data, unsigned usize) {
  uint32_t offset;
  int err;

  offset = u32_from_uint(usize);
  err = file_read(tar, data, usize);
  //tar->pos += size;
  tar->pos = addu32(tar->pos, offset);
  return err;
}


static int twrite(mtar_t *tar, const void *data, unsigned usize) {
  uint32_t offset;
  int err;

  offset = u32_from_uint(usize);
  err = file_write(tar, data, usize);
  //tar->pos += size;
  tar->pos = addu32(tar->pos, offset);
  return err;
}


static int write_null_bytes(mtar_t *tar, unsigned n) {
  int err;
  unsigned i;
  char nul = '\0';
  unsigned  m = n / TAR_BLOCK_SZ;

  /* calculate remaining nulls r */
  n %= TAR_BLOCK_SZ;

  /* make sure block buffer contains nulls */
  memset(block, 0, TAR_BLOCK_SZ);

  /* write nulls in blocks */
  for (i = 0; i < m; i++) {
    err = twrite(tar, block, TAR_BLOCK_SZ);
    if (err) {
      return err;
    }
  }

  /* write any remaining nulls */
  if (n > 0) {
    err = twrite(tar, block, n);
    if (err) {
      return err;
    }
  }
  return MTAR_ESUCCESS;
}


static int raw_to_header(mtar_header_t *h, const mtar_raw_header_t *rh) {
  unsigned chksum1, chksum2;

  /* If the checksum starts with a null byte we assume the record is NULL */
  if (*rh->checksum == '\0') {
    return MTAR_ENULLRECORD;
  }

  /* Build and compare checksum */
  chksum1 = checksum(rh);
  sscanf(rh->checksum, "%o", &chksum2);

  if (chksum1 != chksum2) {
    return MTAR_EBADCHKSUM;
  }

  /* Load raw header into header */
  sscanf(rh->mode, "%o", &h->mode);
  sscanf(rh->owner, "%o", &h->owner);
  //sscanf(rh->size, "%o", &h->size);
  h->size = strtou32(rh->size, NULL, 8);


  sscanf(rh->mtime, "%o", &h->mtime);
  h->type = rh->type;
  strcpy(h->name, rh->name);
  strcpy(h->linkname, rh->linkname);

  return MTAR_ESUCCESS;
}


static int header_to_raw(mtar_raw_header_t *rh, const mtar_header_t *h) {
  unsigned chksum;
  int i, j;

  /* Load header into raw header */
  memset(rh, 0, sizeof(*rh));
  sprintf(rh->mode, "%o", h->mode);
  sprintf(rh->owner, "%o", h->owner);

  prt_u32_octal(rh->size, h->size);
  sprintf(rh->mtime, "%o", h->mtime);
  rh->type = h->type ? h->type : MTAR_TREG;
  strcpy(rh->name, h->name);
  strcpy(rh->linkname, h->linkname);

  /* Calculate and write checksum */
  chksum = checksum(rh);
  sprintf(rh->checksum, "%06o", chksum);
  rh->checksum[7] = ' ';

  return MTAR_ESUCCESS;
}

const char* mtar_strerror(int err) {
  switch (err) {
    case MTAR_ESUCCESS     : return "success";
    case MTAR_EFAILURE     : return "failure";
    case MTAR_EOPENFAIL    : return "could not open";
    case MTAR_EREADFAIL    : return "could not read";
    case MTAR_EWRITEFAIL   : return "could not write";
    case MTAR_ESEEKFAIL    : return "could not seek";
    case MTAR_EBADCHKSUM   : return "bad checksum";
    case MTAR_ENULLRECORD  : return "null record";
    case MTAR_ENOTFOUND    : return "file not found";
  }
  return "unknown error";
}

static int file_close(mtar_t *tar) {
  fclose(tar->stream);
  return MTAR_ESUCCESS;
}


int mtar_open(mtar_t *tar, const char *filename, const char *mode) {
  int err;
  static mtar_header_t h;

  /* Init tar struct and functions */
  memset(tar, 0, sizeof(*tar));

  /* Open file */
  tar->stream = fopen(filename, mode);
  if (!tar->stream) {
    return MTAR_EOPENFAIL;
  }
  /* Read first header to check it is valid if mode is `r` */
  if (*mode == 'r') {
    err = mtar_read_header(tar, &h);
    if (err != MTAR_ESUCCESS) {
      mtar_close(tar);
      return err;
    }
  }

  /* Return ok */
  return MTAR_ESUCCESS;
}


int mtar_close(mtar_t *tar) {
  return file_close(tar);
}


int mtar_seek(mtar_t *tar, pos_t pos) {
  int err = file_seek(tar, pos);
  tar->pos = pos;
  return err;
}


int mtar_rewind(mtar_t *tar) {
  uint32_t zero = {0, 0};

  tar->remaining_data = zero;
  tar->last_header = zero;
  return mtar_seek(tar, zero);
}


int mtar_next(mtar_t *tar) {
  int err;
  uint32_t n, rh_size;
  static mtar_header_t h;
  /* Load header */
  err = mtar_read_header(tar, &h);
  if (err) {
    return err;
  }
  /* Seek to next record */
  n = round_up(h.size);
  rh_size = u32_from_uint(sizeof(mtar_raw_header_t));
  n = addu32(n, rh_size);
  n = addu32(n, tar->pos);
  return mtar_seek(tar, n);
}


int mtar_find(mtar_t *tar, const char *name, mtar_header_t *h) {
  int err;
  static mtar_header_t header;
  /* Start at beginning */
  err = mtar_rewind(tar);
  if (err) {
    return err;
  }
  /* Iterate all files until we hit an error or find the file */
  while ( (err = mtar_read_header(tar, &header)) == MTAR_ESUCCESS ) {
    if ( !strcmp(header.name, name) ) {
      if (h) {
        *h = header;
      }
      return MTAR_ESUCCESS;
    }
    mtar_next(tar);
  }
  /* Return error */
  if (err == MTAR_ENULLRECORD) {
    err = MTAR_ENOTFOUND;
  }
  return err;
}


int mtar_read_header(mtar_t *tar, mtar_header_t *h) {
  int err;
  //static mtar_raw_header_t rh;
  /* Save header position */
  tar->last_header = tar->pos;
  /* Read raw header */
  err = tread(tar, &rh, sizeof(rh));
  if (err) {
    return err;
  }
  /* Seek back to start of header */
  err = mtar_seek(tar, tar->last_header);
  if (err) {
    return err;
  }
  /* Load raw header into header struct and return */
  return raw_to_header(h, &rh);
}


int mtar_read_data(mtar_t *tar, void *ptr, unsigned size) {
  int err;
  uint32_t offset;
  static mtar_header_t h;

  /* If we have no remaining data then this is the first read, we get the size,
   * set the remaining data and seek to the beginning of the data */
  if (IS_ZERO(tar->remaining_data)) {
    /* Read header */
    err = mtar_read_header(tar, &h);
    if (err) {
      return err;
    }
    /* Seek past header and init remaining data */
    offset = u32_from_uint(sizeof(mtar_raw_header_t));
    offset = addu32(tar->pos, offset);
    err = mtar_seek(tar, offset);
    if (err) {
      return err;
    }
    tar->remaining_data = h.size;
  }
  /* Read data */
  err = tread(tar, ptr, size);
  if (err) {
    return err;
  }
  //tar->remaining_data -= size;
  offset = u32_from_uint(size);
  tar->remaining_data = subu32(tar->remaining_data, offset);
  /* If there is no remaining data we've finished reading and seek back to the
   * header */
  if (IS_ZERO(tar->remaining_data)) {
    return mtar_seek(tar, tar->last_header);
  }
  return MTAR_ESUCCESS;
}


int mtar_write_header(mtar_t *tar, const mtar_header_t *h) {
  //static mtar_raw_header_t rh;
  /* Build raw header and write */
  header_to_raw(&rh, h);
  tar->remaining_data = h->size;
  return twrite(tar, &rh, sizeof(rh));
}


int mtar_write_file_header(mtar_t *tar, const char *name, uint32_t size) {
  static mtar_header_t h;
  /* Build header */
  memset(&h, 0, sizeof(h));
  strcpy(h.name, name);
  h.size = size;
  h.type = MTAR_TREG;
  h.mode = 0664;
  /* Write header */
  return mtar_write_header(tar, &h);
}


int mtar_write_dir_header(mtar_t *tar, const char *name) {
  static mtar_header_t h;
  /* Build header */
  memset(&h, 0, sizeof(h));
  strcpy(h.name, name);
  h.type = MTAR_TDIR;
  h.mode = 0775;
  /* Write header */
  return mtar_write_header(tar, &h);
}


int mtar_write_data(mtar_t *tar, const void *data, unsigned size) {
  int err;
  uint32_t data_size;
  unsigned padding;

  data_size = u32_from_uint(size);
  /* Write data */
  err = twrite(tar, data, size);
  if (err) {
    return err;
  }
  /* tar->remaining_data -= size */
  tar->remaining_data = subu32(tar->remaining_data, data_size);
  /* Write padding if we've written all the data for this file */
  if (IS_ZERO(tar->remaining_data)) {
    data_size = round_up(tar->pos);
    data_size = subu32(data_size, tar->pos);
    padding =  uint_from_u32(data_size);
    return write_null_bytes(tar, padding);
  }
  return MTAR_ESUCCESS;
}


int mtar_finalize(mtar_t *tar) {
  /* Write two NULL records */
  return write_null_bytes(tar, sizeof(mtar_raw_header_t) * 2);
}

#include "microtar.h"
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <math32.h>

mtar_t tar;
mtar_header_t h;
int err;

/*
 * Adjust path for concatenation with file name
 *
 * Returns: path without trailing separator,
 *   Null for current directory ('.') path
 *   or empty string for root ('/') path
 */
char * adjust_path(char *p) {
  int last = strlen(p) - 1;

  /* for current directory, no path to pre-pend */
  if (!strcmp(p, ".")) return NULL;

  /* remove any trailing path separator */
  if (p[last] == '/') p[last] = '\0';

  return p;
}

/*
 * Check that the string "p/fn",
 * for file name fn with apath p,
 * fits inside the buffer.
 */
int is_within(char *p, char *fn) {
  int len = p ? strlen(p) : 0;

  /* include separator in between path / name and terminating null */
  len += (strlen(fn) + 2);

  return (len < TAR_BLOCK_SZ);
}

/*
 * Handle an error condition
 */
int error(int e, mtar_t *t, FILE* f) {
  if (e)
    fprintf(stderr, "Error: %s\n", mtar_strerror(e));
  if (t)
    mtar_close(t);
  if (f)
    fclose(f);
  return MTAR_EFAILURE;
}

int add_file(char *name, char *path, int verbose) {
  FILE *fdest;
  off_t origin = {0,0};
  pos_t fsize;
  uint32_t total_size;
  uint32_t remaining;
  int chunk;
  int blkcnt = 0;

  /* remove trailing separator */
  path = adjust_path(path);


  if (!is_within(path, name)) {
    fprintf(stderr, "Path too long!");
    return error(0, &tar, NULL);
  }

  if (path) {
    /* add path to name */
    sprintf(block, "%s/%s", path, name);
  } else {
    strcpy(block, name);
  }

  if (verbose)
    printf("Adding file at %s\n", block);

  fdest = fopen(block, "r");

  if (fdest == NULL) {
    fprintf(stderr, "Error: file %s not found.\n", block);
    return error(0, &tar, NULL);
  }

  fseek32(fdest, origin, SEEK_END);
  fgetpos(fdest, &fsize);
  rewind(fdest);

  total_size = fsize;

  if (verbose) {
    printf("Writing header for file %s\n", name);
  }

  err = mtar_write_file_header(&tar, name, total_size);

  if (err != MTAR_ESUCCESS) {
    return error(err, &tar, fdest);
  }

  if (verbose) {
    u32toa(total_size, block);
    printf("Writing %s bytes data for file %s.\n", block, name);
  }

  remaining = total_size;
  /* set total_size to block size */
  total_size = u32_from_uint(TAR_BLOCK_SZ);

  /* while (remaining != 0) */
  while (remaining.low || remaining.high) {
    /* chunk = (remaining > TAR_BLOCK_SZ) ? TAR_BLOCK_SZ : remaining */
    chunk = (cmpu32(remaining, total_size) >= 1) ? TAR_BLOCK_SZ :  uint_from_u32(remaining);

    /* Read next chunk into buffer */
    fread(block, 1, chunk, fdest);

    /* Write chunk to archive */
    err = mtar_write_data(&tar, block, chunk);
    if (err != MTAR_ESUCCESS) break;

    /* remaining -= chunk */
    remaining = subu32(remaining, u32_from_uint(chunk));


    if (verbose) {
      /* every 16 blocks print status update */
      blkcnt = ++blkcnt % 16;
      if (!blkcnt) {
        u32toa(remaining, block);
        printf("%s bytes remaining\n", block);
      }
    } // if blkcnt
  }

  /* always close file */
  fclose(fdest);

  if (err != MTAR_ESUCCESS) {
      return error(err, &tar, NULL);
  }

  return MTAR_ESUCCESS;
}

int create_file_dir(char *archive, char *path, DIR *dirp, int verbose) {
  struct dirent *entry;
  char *fname;

  if (verbose)
    printf("Creating tar file %s\n", archive);

  /* Open archive */
  err = mtar_open(&tar, archive, "w");
  if (err != MTAR_ESUCCESS) {
    return error(err, NULL, NULL);
  }

  while (entry = readdir(dirp)) {
    /* skip sub-directories and hidden or system files */
    if (DE_SPECIAL(entry)) continue;
    fname = entry->d_name;

    /* don't archive an archive in itself */
    if (!strcmp(fname, archive)) continue;

    err = add_file(fname, path, verbose);
    /* if we get an error, quit immediately */
    if (err != MTAR_ESUCCESS)
      break;
  } // while

  closedir(dirp);

  if (err == MTAR_ESUCCESS) {
    if (verbose)
      printf("Finalizing tar file\n");
    /* Finalize and close */
    err = mtar_finalize(&tar);
    if (err != MTAR_ESUCCESS) {
      return error(err, &tar, NULL);
    }

    if (verbose)
      printf("Closing tar file\n");
    err = mtar_close(&tar);
    if (verbose)
      printf("Archive created successfully\n");
  }
}

int create_file_list(char *archive, int count, char *args[], int verbose) {
  char *fname;
  int  i;

  if (verbose)
    printf("Creating tar file %s\n", archive);
  if (verbose)
    printf("Adding %d files.\n", count);
  /* Open archive */
  err = mtar_open(&tar, archive, "w");
  if (err != MTAR_ESUCCESS) {
    return error(err, NULL, NULL);
  }

  /* Write all files */
  for (i = 0; i < count; i++) {
      fname = args[i];
      if (verbose)
        printf("Adding file %s\n", fname);
      err = add_file(fname, NULL, verbose);
      /* if we get an error, quit immediately */
      if (err != MTAR_ESUCCESS)
        break;
  }
  if (err == MTAR_ESUCCESS) {
    if (verbose)
      printf("Finalizing tar file\n");
    /* Finalize and close */
    err = mtar_finalize(&tar);

    if (err != MTAR_ESUCCESS) {
      return error(err, &tar, NULL);
    }

    if (verbose)
      printf("Closing tar file\n");
    err = mtar_close(&tar);
    if (verbose)
      printf("Archive created successfully\n");
  }
}


int inspect_archive(const char *filename) {
  int retval = 0;
  const char *type_str;

  /* Open archive */
  err = mtar_open(&tar, filename, "r");
  if (err != MTAR_ESUCCESS) {
      fprintf(stderr, "Error opening %s\n",
              filename);
      return error(err, NULL, NULL);
  }

  printf("Archive: %s\n", filename);
  printf("%-40s %10s %6s\n", "Name", "Size", "Type");
  printf("----------------------------------------------------------\n");

  retval = 0;
  /* Iterate all entries */
  while ((err = mtar_read_header(&tar, &h)) == MTAR_ESUCCESS) {
      switch (h.type) {
          case MTAR_TREG:  type_str = "file"; break;
          case MTAR_TDIR:  type_str = "dir"; break;
          case MTAR_TLNK:  type_str = "link"; break;
          default:         type_str = "other"; break;
      }

      /* write 32-bit number into buffer for listing */
      u32toa(h.size, block);
      printf("%-40s %10s %6s\n", h.name, block, type_str);

      /* Skip to next entry */
      err = mtar_next(&tar);
      if (err != MTAR_ESUCCESS) {
          fprintf(stderr, "Error advancing:\n");
          return error(err, &tar, NULL);
      }
  }
  /* MTAR_ENULLRECORD is expected at end */
  if (err != MTAR_ENULLRECORD) {
      fprintf(stderr, "Error reading archive:\n");
      return error(err, &tar, NULL);
  }

  mtar_close(&tar);
  return MTAR_ESUCCESS;
}


int extract_files(const char *tarfile, char *path, const int verbose) {
  FILE *fdest;
  int chunk = 0;
  int blkcnt = 0;
  uint32_t blksize;
  uint32_t bytes_read;
  uint32_t remaining;

  /* Convert unsigned constant to 32-bit number */
  blksize = u32_from_uint(TAR_BLOCK_SZ);

  err = mtar_open(&tar, tarfile, "r");
  if (err != MTAR_ESUCCESS) {
      return err;
  }

  while ((err = mtar_read_header(&tar, &h)) == MTAR_ESUCCESS) {

    /* check type and skip, if not normal file */
    if (h.type != MTAR_TREG) {
      if (verbose)
        printf("Unsupported file type %d\n", h.type);
      continue;
    }

    /* remove trailing separator */
    path = adjust_path(path);

    if (!is_within(path, h.name)) {
      fprintf(stderr, "Path too long!");
      return error(0, &tar, NULL);
    }

    if (path) {
      /* add path to name */
      sprintf(block, "%s/%s", path, h.name);
    } else {
      strcpy(block, h.name);
    }

    if (verbose) {
       printf("Extracting %s\n", h.name);
    }

    fdest = fopen(block, "w");

    if (!fdest) {
      fprintf(stderr, "Unable to open file %s\n", block);
      return error(err, &tar, fdest);
    }

    /* set bytes_read to zero */
    bytes_read.high = 0;
    bytes_read.low = 0;

    /* while (bytes_read < h.size) */
    while (cmpu32(bytes_read, h.size) < 0) {

      remaining = subu32(h.size, bytes_read);

      chunk = (cmpu32(remaining, blksize) < 0) ?
                                uint_from_u32(remaining) : TAR_BLOCK_SZ;
      /* Read file data */
      err = mtar_read_data(&tar, block, chunk);
      if (err != MTAR_ESUCCESS) {
        return error(err, &tar, fdest);
      }

      /* Process chunk */
      fwrite(block, 1, chunk, fdest);
      //bytes_read += chunk;
      bytes_read = addu32(bytes_read, u32_from_uint(chunk));
      if (verbose) {
        /* every 16 blocks print status update */
        blkcnt = ++blkcnt % 16;
        if (!blkcnt) {
          u32toa(remaining, block);
          printf("%s bytes remaining\n", block);
        }
      }
    } // while


    /* Write to output file */
    fclose(fdest);

    if (verbose) {
      u32toa(bytes_read, block);
      printf("Extracted %s bytes\n", block);
    }

    /* Advance to next entry */
    mtar_next(&tar);
  } // while mtar_read_header

  mtar_close(&tar);
  return (err == MTAR_ENULLRECORD) ? MTAR_ESUCCESS : err;
}

void usage() {
  printf("Usage:\nList: tar -t[v|f] archive\n");
  printf("Create: tar -c[v|f] archive * | [path] | [[file1][file2]...]\n");
  printf("Extract: tar -x[v|f|] archive [path]\n");
}

int main(int argc, char *argv[]) {
  int i = 0;
  int opt_c = 0;
  int opt_v = 0;
  int opt_t = 0;
  int opt_x = 0;
  int bad_opt = 0;
  int flags  = 0;
  char *opts;
  char c;
  char *archive = NULL;
  DIR *dirp;
  char *path;

  int result = 0;

  if (argc < 3) {
    usage();
    return -1;
  }

  /* first argument is the options list */
  opts = argv[1];

  if (opts[0] != '-') {
      usage();
      return -1;
  }

  for (i = 1; opts[i]; i++) {
    c = opts[i];
    if (c == 'c')  opt_c = 1;
    /* ignore f option */
    else if (c == 'f') continue;
    else if (c == 't') opt_t = 1;
    else if (c == 'v') opt_v = 1;
    else if (c == 'x') opt_x = 1;
    else {
     bad_opt = 1;
     break;
   } // else
  }  // for

  /* check for contradictory options */
  flags = opt_c + opt_t + opt_x;

  if (bad_opt || flags != 1) {
    if (bad_opt) {
      fprintf(stderr, "Unknown option '%c'\n", c);
    } // if bad_opt
    if (flags != 1) {
      fprintf(stderr, "Must have only one 'c', 't' or 'x' option specified.\n");
    } // if flags
    usage();
    return -1;
  } // if bad_opt || flags

  /* the archive name comes after options */
  archive = argv[2];

  if (opt_c) {
    /* create requires 3 arguments minimal */
    if (argc == 4) {
      if (opt_v) {
        printf("Creating archive file %s:\n", archive);
      } //if opt_v
      /* current directory is default */
      if (!strcmp(argv[3], "*")) {
        path = ".";
      } else {
        path = argv[3];
      } // if-else

      dirp = opendir(path);

      /* if directory add all files in it to archive */
      if (dirp) {
        if (opt_v) {
          printf("Creating files from directory\n");
        } // if opt_v
        return create_file_dir(archive, path, dirp, opt_v);
      } // if dirp
    } // if argc == 4
    if (opt_v) {
      printf("Creating files from arg list\n");
    } // if opt_v
    return create_file_list(archive, argc-3, argv+3, opt_v);
    return 0;
  } else if (opt_t) {
    if (opt_v) {
      printf("Listing archive file %s:\n", archive);
    } // if opt_v
    result = inspect_archive(archive);
  } else if (opt_x) {
    /* check for optional directory */
    if (argc == 4) {
      path = argv[3];
      /* Asterisk indicates current directory */
      if (!strcmp(path, "*")) {
        path = NULL;
      }
    } else {
      path = NULL;
    } // if - else argc == 4
    return extract_files(archive, path, opt_v);
  } else {
    /* just in case */
    usage();
    return -1;
  } // if - else if opt_c
}

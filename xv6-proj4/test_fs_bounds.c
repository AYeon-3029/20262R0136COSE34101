#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"
#include "fs.h"

static void
fail(char *message, int block)
{
  printf(2, "test_fs_bounds: FAIL: %s (block %d)\n", message, block);
  exit();
}

int
main(void)
{
  uint buf[BSIZE / sizeof(uint)];
  struct stat st;
  int fd, i, j;
  int boundaries[] = {
    NDIRECT, NDIRECT + 1,
    NDIRECT + NINDIRECT, NDIRECT + NINDIRECT + 1,
    NDIRECT + 2 * NINDIRECT, NDIRECT + 2 * NINDIRECT + 1,
    MAXFILE
  };
  int next = 0;

  unlink("bounds.tmp");
  fd = open("bounds.tmp", O_CREATE | O_WRONLY);
  if(fd < 0)
    fail("open for writing", 0);

  for(i = 0; i < MAXFILE; i++){
    for(j = 0; j < BSIZE / sizeof(uint); j++)
      buf[j] = i * (BSIZE / sizeof(uint)) + j;
    if(write(fd, buf, BSIZE) != BSIZE)
      fail("write", i);
    if(i + 1 == boundaries[next]){
      if(fstat(fd, &st) < 0 || st.size != (i + 1) * BSIZE)
        fail("size at boundary", i);
      printf(1, "write boundary %d blocks: ok\n", i + 1);
      next++;
    }
  }

  if(write(fd, buf, 1) != -1)
    fail("write beyond MAXFILE was accepted", MAXFILE);
  if(fstat(fd, &st) < 0 || st.size != MAXFILE * BSIZE)
    fail("size changed after rejected write", MAXFILE);
  printf(1, "MAXFILE limit: ok\n");
  close(fd);

  fd = open("bounds.tmp", O_RDONLY);
  if(fd < 0)
    fail("open for reading", 0);
  next = 0;
  for(i = 0; i < MAXFILE; i++){
    if(read(fd, buf, BSIZE) != BSIZE)
      fail("read", i);
    for(j = 0; j < BSIZE / sizeof(uint); j++){
      if(buf[j] != i * (BSIZE / sizeof(uint)) + j)
        fail("data mismatch", i);
    }
    if(i + 1 == boundaries[next]){
      printf(1, "read boundary %d blocks: ok\n", i + 1);
      next++;
    }
  }
  if(read(fd, buf, 1) != 0)
    fail("EOF", MAXFILE);
  close(fd);
  if(unlink("bounds.tmp") < 0)
    fail("cleanup", MAXFILE);
  printf(1, "test_fs_bounds: all tests passed\n");
  exit();
}

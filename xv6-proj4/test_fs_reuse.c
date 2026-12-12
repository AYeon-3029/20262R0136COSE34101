#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"
#include "fs.h"

static void
fail(char *message, int round, int block)
{
  printf(2, "test_fs_reuse: FAIL: %s (round %d, block %d)\n",
         message, round + 1, block);
  exit();
}

static void
removefile(int round)
{
  struct stat st;

  if(unlink("reuse.tmp") < 0)
    fail("unlink", round, 0);
  if(stat("reuse.tmp", &st) != -1)
    fail("deleted name still exists", round, 0);
}

int
main(void)
{
  uint buf[BSIZE / sizeof(uint)];
  struct stat st;
  int fd, round, i, j;

  unlink("reuse.tmp");
  for(round = 0; round < 3; round++){
    fd = open("reuse.tmp", O_CREATE | O_WRONLY);
    if(fd < 0)
      fail("create", round, 0);
    if(fstat(fd, &st) < 0 || st.size != 0)
      fail("new file is not empty", round, 0);
    for(i = 0; i < MAXFILE; i++){
      for(j = 0; j < BSIZE / sizeof(uint); j++)
        buf[j] = (round * MAXFILE + i) * (BSIZE / sizeof(uint)) + j;
      if(write(fd, buf, BSIZE) != BSIZE)
        fail("write", round, i);
    }
    if(fstat(fd, &st) < 0 || st.size != MAXFILE * BSIZE)
      fail("file size", round, MAXFILE);
    close(fd);

    fd = open("reuse.tmp", O_RDONLY);
    if(fd < 0)
      fail("reopen", round, 0);
    if(round == 2)
      removefile(round);
    for(i = 0; i < MAXFILE; i++){
      if(read(fd, buf, BSIZE) != BSIZE)
        fail("read", round, i);
      for(j = 0; j < BSIZE / sizeof(uint); j++){
        if(buf[j] != (round * MAXFILE + i) * (BSIZE / sizeof(uint)) + j)
          fail("data mismatch", round, i);
      }
    }
    if(read(fd, buf, 1) != 0)
      fail("EOF", round, MAXFILE);
    close(fd);
    if(round != 2)
      removefile(round);
    printf(1, "round %d: %d blocks verified and deleted\n", round + 1, MAXFILE);
  }
  printf(1, "test_fs_reuse: all tests passed\n");
  exit();
}

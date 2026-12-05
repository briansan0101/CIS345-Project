#include "types.h"
#include "stat.h"
#include "user.h"

#define PGSIZE 4096

static char*
alloc_aligned_pages(int num_pages)
{
   char *p = sbrk((num_pages + 1) * PGSIZE);
   uint addr;

  if (p == (char *)-1)
     return 0;

   addr = (uint)p;
   if ((addr & (PGSIZE -1)) !=0)
     addr = (addr + PGSIZE - 1) & ~(PGSIZE - 1);

   return (char *)addr;
}
  static void
  clear_bits(char *base, int num_pages)
{
  uint dummy = 0;
   if (pgaccess(base, num_pages, &dummy) < 0) {
    printf(1, "clear_bits failed\n");
    exit();
 }

}

static int
count_bits(uint x)
{
  int c = 0;
  while (x != 0) {
  c += (x & 1U);
  x >>= 1;
}
  return c;
}


static void
experiment (char *buf16)
{

volatile char *v = (volatile char *)buf16;
uint mask;
int interv, a;

clear_bits(buf16, 16);
 for(interv =1; interv <10; interv++) {
 for (a = 0; a < 16; a++) {
  int page = a % 2;
  v[page * PGSIZE + a] = (char)(interv + a);
}
 mask = 0;
 if (pgaccess(buf16, 16, &mask) < 0) {
  printf(1, "concentrated pgaccess failed\n");
  exit();
}
 printf(1, "exp concentrated interval %d : %d distinct pages , mask 0x%x\n", interv, count_bits(mask), mask);
}

clear_bits(buf16, 16);
 for (interv = 1; interv <= 10; interv++) {
  for (a = 0; a < 16; a++) {
    v[a * PGSIZE + interv] = (char)(interv + a);
}
mask = 0;
  if(pgaccess(buf16, 16, &mask) < 0) {
     printf(1, "spread pgaccess failed\n");
     exit();
}
   printf(1, "exp spread interval %d: %d distinct pages , mask 0x%x\n", interv, count_bits(mask), mask);
 }
}


 int
main(void)
{
  uint mask;
  volatile char *vbuf;
  char *buf32 = alloc_aligned_pages(32);

  if (!buf32) {
    printf(1, "sbrk failed\n");
    exit();
}

  vbuf = (volatile char *)buf32;

  clear_bits(buf32, 8);
  mask = 0;
{
  volatile char sink = vbuf[0 * PGSIZE];
   (void)sink;
}
  vbuf[3 * PGSIZE] = 1;
  vbuf[7 * PGSIZE] = 2;
   if(pgaccess(buf32, 8, &mask) < 0) {
   printf(1, "test 1 failed\n");
   exit();
}
  printf(1, "test 1- 8p r0 w3 w7: 0x%x , expected 0x89\n", mask);

  mask= 0xffffffff;
  if(pgaccess(buf32, 8, &mask) < 0) {
  printf(1, "test 2 failed\n");
  exit();
}

 printf(1, "test 2- rescan: 0x%x , expected 0x0\n", mask);

  clear_bits(buf32, 8);
  mask = 0;
  vbuf[3 * PGSIZE] = 3;
  if(pgaccess(buf32, 8, &mask) < 0) {
  printf(1, "test 3 failed\n");
  exit();
}
printf(1, "test 3- touch p3; 0x%x , expected 0x8\n" , mask);


 clear_bits(buf32, 32);
 mask = 0;
 vbuf[31 * PGSIZE] = 4;
 if (pgaccess(buf32, 32, &mask) < 0) {
   printf(1, "test 4 failed\n");
   exit();
}
 printf(1, "test 4- 32p touch p31: 0x%x , expected 0x80000000\n", mask);

mask = 0;
 if(pgaccess(buf32 + 1, 8, &mask) != -1) {
  printf(1, "unaligned base should return -1\n");
  exit();
}
 if(pgaccess(buf32, 0, &mask) != -1) {
  printf(1, "num_pages 0 should return -1\n");
  exit();
}
 if(pgaccess(buf32, 8, (uint *)0xffffffff) != -1) {
  printf(1, "invalid mask ptr should return -1\n");
  exit();
}
 printf(1, "test 5- invalid args/ptr: \n");

clear_bits(buf32, 8);
vbuf[3 * PGSIZE] = 5;
if (pgaccess(buf32, 8, (uint *)0xffffffff) != -1) {
  printf(1, "test 6 invalid ptr should return -1\n");
  exit();
}
  mask = 0;
  if (pgaccess(buf32, 8, &mask) < 0) {
  printf(1," test 6 retry failed\n");
  exit();
}
  printf(1, "test 6- touch p3, bad ptr, retry: 0x%x expected 0x8\n", mask);

 char *buf16= alloc_aligned_pages(16);
  if(!buf16) {
    printf(1, "sbrk for 16 pages failed\n");
    exit();
}
  experiment(buf16);

  printf(1, "Finished running\n");
  exit();
}


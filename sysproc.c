#include "types.h"
#include "x86.h"
#include "defs.h"
#include "date.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"

int
sys_fork(void)
{
  return fork();
}

int
sys_exit(void)
{
  exit();
  return 0;  // not reached
}

int
sys_wait(void)
{
  return wait();
}

int
sys_kill(void)
{
  int pid;

  if(argint(0, &pid) < 0)
    return -1;
  return kill(pid);
}

int
sys_getpid(void)
{
  return myproc()->pid;
}

int
sys_sbrk(void)
{
  int addr;
  int n;

  if(argint(0, &n) < 0)
    return -1;
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

int
sys_sleep(void)
{
  int n;
  uint ticks0;

  if(argint(0, &n) < 0)
    return -1;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(myproc()->killed){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

// return how many clock tick interrupts have occurred
// since start.
int
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

static inline void
invlpg(void *addr)

{
asm volatile("invlpg (%0)" : : "r" (addr) : "memory");
}
int
sys_pgaccess(void)
{
int start_val;
int num_page;
char *mask_ptr;
uint start;
uint end;
uint result = 0;
uint mask_start;
uint mask_end;
int i;
struct proc *curproc = myproc();

if (argint(0, &start_val) < 0 || argint(1, &num_page) < 0 || argptr(2, &mask_ptr, sizeof(uint)) < 0)
return -1;

if(num_page < 1 || num_page > 32)
return -1;

start = (uint)start_val;
 if ((start & (PGSIZE -1)) !=0)
return -1;

 if ((uint)num_page * PGSIZE / PGSIZE != (uint)num_page)
 return -1;

end = start + (uint)num_page * PGSIZE;
 if (end < start || end > curproc->sz)
return -1;


 for (i=0; i < num_page; i++) {
uint va = start + (uint)i * PGSIZE;
 pte_t *pte = walkpgdir(curproc->pgdir, (void *)va, 0);
  if (!pte || !(*pte & PTE_P) || !(*pte & PTE_U))
  return -1;
}

mask_start = (uint)mask_ptr;
 if(mask_start + sizeof(uint) < mask_start)
  return -1;
mask_end = mask_start + sizeof(uint);
 if (mask_end > curproc->sz)
 return -1;

 if (!(mask_end <= start || mask_start>= end))
 return -1;

for(uint mva = PGROUNDDOWN(mask_start); mva < mask_end; mva += PGSIZE) {
pte_t *mpte = walkpgdir(curproc->pgdir, (void *)mva, 0);
 if(!mpte || !(*mpte & PTE_P) || !(*mpte & PTE_U) || !(*mpte & PTE_W))
  return -1;
}

for (i = 0; i < num_page; i++) {
 uint va = start + (uint)i * PGSIZE;
 pte_t *pte = walkpgdir(curproc->pgdir, (void *)va, 0);
  if(*pte & PTE_A)
  result |= (1U << i);
 *pte &= ~PTE_A;
 invlpg((void *)va);
}

if (copyout(curproc->pgdir, (uint)mask_ptr, (char *)&result, sizeof(result)) < 0)
 return -1;

return 0;
}

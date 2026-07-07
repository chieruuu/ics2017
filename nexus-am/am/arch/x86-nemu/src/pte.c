#include <x86.h>

#define PG_ALIGN __attribute((aligned(PGSIZE)))

static PDE kpdirs[NR_PDE] PG_ALIGN;
static PTE kptabs[PMEM_SIZE / PGSIZE] PG_ALIGN;
static void* (*palloc_f)();
static void (*pfree_f)(void*);

_Area segments[] = {      // Kernel memory mappings
  {.start = (void*)0,          .end = (void*)PMEM_SIZE}
};

#define NR_KSEG_MAP (sizeof(segments) / sizeof(segments[0]))

// 初始化分页机制并开启分页
void _pte_init(void* (*palloc)(), void (*pfree)(void*)) {
  palloc_f = palloc;
  pfree_f = pfree;

  int i;

  // make all PDEs invalid
  for (i = 0; i < NR_PDE; i ++) {
    kpdirs[i] = 0;
  }

  PTE *ptab = kptabs;
  for (i = 0; i < NR_KSEG_MAP; i ++) {
    uint32_t pdir_idx = (uintptr_t)segments[i].start / (PGSIZE * NR_PTE);
    uint32_t pdir_idx_end = (uintptr_t)segments[i].end / (PGSIZE * NR_PTE);
    for (; pdir_idx < pdir_idx_end; pdir_idx ++) {
      // fill PDE
      kpdirs[pdir_idx] = (uintptr_t)ptab | PTE_P;

      // fill PTE
      PTE pte = PGADDR(pdir_idx, 0, 0) | PTE_P;
      PTE pte_end = PGADDR(pdir_idx + 1, 0, 0) | PTE_P;
      for (; pte < pte_end; pte += PGSIZE) {
        *ptab = pte;
        ptab ++;
      }
    }
  }

  set_cr3(kpdirs);
  set_cr0(get_cr0() | CR0_PG);
}

// 为一个新进程创建独立地址空间
void _protect(_Protect *p) {
  PDE *updir = (PDE*)(palloc_f());
  p->ptr = updir;
  // map kernel space
  for (int i = 0; i < NR_PDE; i ++) {
    updir[i] = kpdirs[i];
  }

  p->area.start = (void*)0x8000000;
  p->area.end = (void*)0xc0000000;
}

void _release(_Protect *p) {
}

void _switch(_Protect *p) {
  set_cr3(p->ptr);
}

// 在指定地址空间 p 中建立一条虚拟地址到物理地址的映射
// 参数:
//   p: 目标地址空间的保护结构指针
//   va: 虚拟地址
//   pa: 物理地址
void _map(_Protect *p, void *va, void *pa) {
  // 获取页目录基址指针
  PDE *pdir = p->ptr;
  
  // x86两级页表结构中，虚拟地址高10位为页目录索引
  // 右移22位(32-10)，取低10位(0x3ff=10位全1)
  uint32_t pd_index = ((uint32_t)va) >> 22 & 0x3ff;
  
  PTE *pt = NULL;
  
  // 虚拟地址中间10位为页表项索引
  // 右移12位(页面大小4KB=2^12)，取低10位
  uint32_t pt_index = ((uint32_t)va) >> 12 & 0x3ff;

  // 检查页目录项是否存在(PTE_P为存在标志位)
  if (pdir[pd_index] & PTE_P) {
    // 页表已存在，提取页表基址(低12位为属性位，需要屏蔽)
    pt = (PTE *)(pdir[pd_index] & ~0xfff);
  } else {
    // 页表不存在，分配新的页表页面
    pt = (PTE *)palloc_f();
    // 设置页目录项：页表基址(低12位置0) + 存在标志位
    pdir[pd_index] = ((uint32_t)pt & ~0xfff) | PTE_P;
  }

  // 设置页表项：物理页基址(低12位置0) + 存在标志位
  // 低12位可用于设置页面属性(如读写、用户/内核权限等)
  pt[pt_index] = ((uint32_t)pa & ~0xfff) | PTE_P;
}


void _unmap(_Protect *p, void *va) {
}

_RegSet *_umake(_Protect *p, _Area ustack, _Area kstack, void *entry, char *const argv[], char *const envp[]) {
   extern void *memcpy(void *,const void*,int);
  //设置_start()的栈帧
  int arg1=0;
  char *arg2=NULL;
  memcpy((void*)ustack.end-4,(void*)arg2,4);
  memcpy((void*)ustack.end-8,(void*)arg2,4);
  memcpy((void*)ustack.end-12,(void*)arg1,4);
  memcpy((void*)ustack.end-16,(void*)arg1,4);
  //trapframe
  _RegSet tf;
  tf.eflags=0x02 | 0x200;  // 启用中断 (FL_IF = 0x200)
  tf.cs=8;
  tf.eip=(uintptr_t)entry;//返回地址为entry
  void *ptf=(void*)(ustack.end-16-sizeof(_RegSet));//tf的基址
  memcpy(ptf,(void*)&tf,sizeof(_RegSet));//把tf压栈

    return (_RegSet*)ptf;


}
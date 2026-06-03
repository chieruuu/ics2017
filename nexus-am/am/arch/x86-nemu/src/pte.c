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



void _map(_Protect *p, void *va, void *pa) {
  // TODO();

  uintptr_t vaddr = (uintptr_t)va;
  uintptr_t paddr = (uintptr_t)pa;

  // va 和 pa 必须页对齐
  if ((vaddr & 0xfff) != 0 || (paddr & 0xfff) != 0) {
    _halt(1);
  }

  // p->ptr 是该进程页目录基地址
  uint32_t *pdir = (uint32_t *)p->ptr;

  uint32_t pdx = (vaddr >> 22) & 0x3ff;
  uint32_t ptx = (vaddr >> 12) & 0x3ff;

  uint32_t *pt;

  // 如果 PDE 不存在，则申请一页作为页表
  if ((pdir[pdx] & PTE_P) == 0) {
    pt = (uint32_t *)palloc_f();

    // 手动清零页表，不能用 memset
    uint8_t *byte_pt = (uint8_t *)pt;
    for (int i = 0; i < PGSIZE; i++) {
      byte_pt[i] = 0;
    }

    // 填写 PDE：页表物理地址 + Present + Write + User
    pdir[pdx] = ((uint32_t)pt & ~0xfff) | PTE_P | PTE_W | PTE_U;
  } else {
    // PDE 已存在，取出页表基地址
    pt = (uint32_t *)(pdir[pdx] & ~0xfff);
  }

  // 填写 PTE：虚拟页 va -> 物理页 pa
  pt[ptx] = (paddr & ~0xfff) | PTE_P | PTE_W | PTE_U;
}


void _unmap(_Protect *p, void *va) {
}

_RegSet *_umake(_Protect *p, _Area ustack, _Area kstack, void *entry, char *const argv[], char *const envp[]) {
  return NULL;
}

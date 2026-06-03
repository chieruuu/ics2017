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
  // 检查 va 和 pa 是否按页对齐
  if (((uintptr_t)va & 0xfff) != 0 || ((uintptr_t)pa & 0xfff) != 0) {
    _halt(1); 
  }

  // 获取页目录基地址
  uint32_t *pdir = (uint32_t *)p->ptr;

  // 计算虚拟地址 va 的页目录项索引 (PDX) 和页表项索引 (PTX)
  // x86 分页结构: 高10位是PDX，中间10位是PTX
  uint32_t pdx = ((uintptr_t)va >> 22) & 0x3ff;
  uint32_t ptx = ((uintptr_t)va >> 12) & 0x3ff;

  // 检查该页目录项 (PDE) 是否有效 (看最低位 Present 位是否为 1)
  if ((pdir[pdx] & 1) == 0) {
    // 如果没有对应的页表，向操作系统申请一页新的物理页作为页表 
    uint32_t *pt = (uint32_t *)palloc_f();

    // 手动将新页表清零 (替代 memset)
    uint8_t *byte_pt = (uint8_t *)pt;
    for (int j = 0; j < 4096; j++) {
      byte_pt[j] = 0;
    }

    // 将新页表的物理基地址填入页目录项，并设置 Present 位 (最低位设为 1)
    pdir[pdx] = (uint32_t)pt | 1;
  }

  // 提取页表基地址 (忽略 PDE 的低 12 位标志位)
  uint32_t *pt = (uint32_t *)(pdir[pdx] & ~0xfff);

  // 在页表中填写物理页基地址 pa，并设置 Present 位 (最低位设为 1)
  pt[ptx] = (uintptr_t)pa | 1;
}


void _unmap(_Protect *p, void *va) {
}

_RegSet *_umake(_Protect *p, _Area ustack, _Area kstack, void *entry, char *const argv[], char *const envp[]) {
  return NULL;
}

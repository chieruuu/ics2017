#include "nemu.h"
#include "device/mmio.h"
#include "memory/mmu.h"

#define PMEM_SIZE (128 * 1024 * 1024)

#define pmem_rw(addr, type) *(type *)({\
    Assert(addr < PMEM_SIZE, "physical address(0x%08x) is out of bound", addr); \
    guest_to_host(addr); \
    })

uint8_t pmem[PMEM_SIZE];

/* Memory accessing interfaces */



static inline bool paging_enabled() {
  return (cpu.cr0 & 0x80000000) != 0;
}

static paddr_t page_translate(vaddr_t addr, bool is_write) {
  // i386 4KB 二级页表：
  // 31        22 21        12 11       0
  // +-----------+------------+----------+
  // | PDE index | PTE index  | offset   |
  // +-----------+------------+----------+

  uint32_t dir_idx = (addr >> 22) & 0x3ff;
  uint32_t tbl_idx = (addr >> 12) & 0x3ff;
  uint32_t offset  = addr & 0xfff;

  // CR3 保存页目录物理基址，高 20 位有效
  paddr_t pdir_base = cpu.cr3 & ~0xfff;

  // 读 PDE
  paddr_t pde_addr = pdir_base + dir_idx * 4;
  PDE pde;
  pde.val = paddr_read(pde_addr, 4);

  if (!pde.present) {
    printf("page_translate failed:\n");
    printf("  va        = 0x%08x\n", addr);
    printf("  cr0       = 0x%08x\n", cpu.cr0);
    printf("  cr3       = 0x%08x\n", cpu.cr3);
    printf("  dir_idx   = 0x%08x\n", dir_idx);
    printf("  tbl_idx   = 0x%08x\n", tbl_idx);
    printf("  pde_addr  = 0x%08x\n", pde_addr);
    printf("  pde.val   = 0x%08x\n", pde.val);

    if (addr < PMEM_SIZE) {
      printf("  temporary identity mapping for kernel address\n");
      return addr;
    }

    assert(0);
  }

  // 实现 accessed 位
  if (!pde.accessed) {
    pde.accessed = 1;
    paddr_write(pde_addr, 4, pde.val);
  }

  // PDE.page_frame 是页表物理页框号
  paddr_t ptable_base = pde.page_frame << 12;

  // 读 PTE
  paddr_t pte_addr = ptable_base + tbl_idx * 4;
  PTE pte;
  pte.val = paddr_read(pte_addr, 4);

  if (!pte.present) {
    printf("page_translate failed:\n");
    printf("  va        = 0x%08x\n", addr);
    printf("  cr0       = 0x%08x\n", cpu.cr0);
    printf("  cr3       = 0x%08x\n", cpu.cr3);
    printf("  dir_idx   = 0x%08x\n", dir_idx);
    printf("  tbl_idx   = 0x%08x\n", tbl_idx);
    printf("  pte_addr  = 0x%08x\n", pte_addr);
    printf("  pte.val   = 0x%08x\n", pte.val);

    if (addr < PMEM_SIZE) {
      printf("  temporary identity mapping for kernel address\n");
      return addr;
    }

    assert(0);
  }

  // 实现 accessed / dirty 位
  if (!pte.accessed || (is_write && !pte.dirty)) {
    pte.accessed = 1;
    if (is_write) {
      pte.dirty = 1;
    }
    paddr_write(pte_addr, 4, pte.val);
  }

  // PTE.page_frame 是物理页框号
  return (pte.page_frame << 12) | offset;
}




uint32_t paddr_read(paddr_t addr, int len) {
  int map_NO = is_mmio(addr);
  if (map_NO != -1) {
    return mmio_read(addr, len, map_NO);
  } else {
    uint32_t ret = 0;
    memcpy(&ret, guest_to_host(addr), len);
    return ret;
  }
}

void paddr_write(paddr_t addr, int len, uint32_t data) {
  int map_NO = is_mmio(addr);
  if (map_NO != -1) {
    mmio_write(addr, len, data, map_NO);
  } else {
    memcpy(guest_to_host(addr), &data, len);
  }
}



uint32_t vaddr_read(vaddr_t addr, int len) {
  if (paging_enabled()) {
    // 检查是否跨页：当前地址在页内的偏移量 + 读取长度 > 4096
    if (((addr & 0xfff) + len) > 0x1000) {
      /* 跨页处理：逐个字节读取并拼接 */
      uint32_t data = 0;
      for (int i = 0; i < len; i++) {
        paddr_t paddr = page_translate(addr + i, false);
        uint32_t b = paddr_read(paddr, 1); // 每次读 1 字节
        data |= (b << (i * 8));            // 拼接到正确的位置
      }
      return data;
    } else {
      paddr_t paddr = page_translate(addr, false);
      return paddr_read(paddr, len);
    }
  }
  return paddr_read(addr, len);
}


void vaddr_write(vaddr_t addr, int len, uint32_t data) {
  if (paging_enabled()) {
    if (((addr & 0xfff) + len) > 0x1000) {
      /* 跨页处理：逐个字节写入 */
      for (int i = 0; i < len; i++) {
        paddr_t paddr = page_translate(addr + i, true);
        paddr_write(paddr, 1, (data >> (i * 8)) & 0xff); // 每次写 1 字节
      }
      return;
    } else {
      paddr_t paddr = page_translate(addr, true);
      paddr_write(paddr, len, data);
      return;
    }
  }
  paddr_write(addr, len, data);
}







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


// 判断当前 CPU 是否需要进行分页地址翻译。
// protect_enable 对应 CR0.PE，表示保护模式是否开启。
// paging 对应 CR0.PG，表示分页机制是否开启。
// 只有 PE 和 PG 同时为 1 时，虚拟地址访问才需要走页表翻译。
static inline bool paging_enabled() {
  return cpu.cr0.protect_enable && cpu.cr0.paging;
}

// 进行分页地址翻译
// CPU 先通过 CR3 找到页目录，再通过 PDE 找到页表，再通过 PTE 找到物理页，最后加上页内偏移得到真正访问的物理地址。
static paddr_t page_translate(vaddr_t addr, bool is_write) {
  uint32_t dir_idx = (addr >> 22) & 0x3ff;
  uint32_t tbl_idx = (addr >> 12) & 0x3ff;
  uint32_t offset  = addr & 0xfff;

  // CR3 保存页目录物理基址，高 20 位有效 
  paddr_t pdir_base = cpu.cr3.val & ~0xfff;

  // 读 PDE
  paddr_t pde_addr = pdir_base + dir_idx * 4;
  PDE pde;
  pde.val = paddr_read(pde_addr, 4);

  if (!pde.present) {
    // 删除了 printf，保留内核恒等映射逻辑 
    if (addr < PMEM_SIZE) {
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
    // 删除了 printf，保留内核恒等映射逻辑 
    if (addr < PMEM_SIZE) {
      return addr;
    }
    assert(0);
  }

  // 实现 accessed / dirty 位，以支持 differential testing 
  if (!pte.accessed || (is_write && !pte.dirty)) {
    pte.accessed = 1;
    if (is_write) {
      pte.dirty = 1;
    }
    paddr_write(pte_addr, 4, pte.val);
  }

  // 返回物理页框号拼接页内偏移
  return (pte.page_frame << 12) | offset;
}



// 从物理地址读取 len 字节数据，并判断该地址是否属于 MMIO 区域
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

// 向物理地址写入 len 字节数据，并判断是否需要交给 MMIO 设备处理。
void paddr_write(paddr_t addr, int len, uint32_t data) {
  int map_NO = is_mmio(addr);
  if (map_NO != -1) {
    mmio_write(addr, len, data, map_NO);
  } else {
    memcpy(guest_to_host(addr), &data, len);
  }
}


// 从虚拟地址读取 len 字节数据。如果分页开启，则先把虚拟地址翻译成物理地址，再调用 paddr_read() 读取物理内存。
// 跨页时必须逐字节翻译，因为前几个字节可能在一个物理页，后几个字节可能在另一个物理页。
// 不能简单地翻译起始地址然后连续读 len 字节，因为虚拟地址连续不代表物理地址连续。跨页时，两页可能映射到完全不同的物理页，所以必须按字节分别翻译。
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


// 向虚拟地址写入 len 字节数据。如果分页开启，则先翻译为物理地址，再调用 paddr_write() 写物理内存。
// vaddr_write() 不只是地址翻译，还会影响页表项状态。因为写入页面后，页面内容已经被修改，所以需要设置 dirty 位，这在真实系统中可用于页面置换和写回判断。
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







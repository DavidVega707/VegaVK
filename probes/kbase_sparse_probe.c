#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#define KBASE_IOCTL_TYPE 0x80

struct kbase_ioctl_version_check {
   uint16_t major;
   uint16_t minor;
};
struct kbase_ioctl_set_flags {
   uint32_t create_flags;
};
union kbase_ioctl_mem_alloc {
   struct {
      uint64_t va_pages;
      uint64_t commit_pages;
      uint64_t extension;
      uint64_t flags;
   } in;
   struct {
      uint64_t flags;
      uint64_t gpu_va;
   } out;
};
struct kbase_mem_aliasing_info {
   uint64_t handle;
   uint64_t offset;
   uint64_t length;
};
union kbase_ioctl_mem_alias {
   struct {
      uint64_t flags;
      uint64_t stride;
      uint64_t nents;
      uint64_t aliasing_info;
   } in;
   struct {
      uint64_t flags;
      uint64_t gpu_va;
      uint64_t va_pages;
   } out;
};

#define KBASE_IOCTL_SET_FLAGS         _IOW(KBASE_IOCTL_TYPE, 1, struct kbase_ioctl_set_flags)
#define KBASE_IOCTL_MEM_ALLOC         _IOWR(KBASE_IOCTL_TYPE, 5, union kbase_ioctl_mem_alloc)
#define KBASE_IOCTL_MEM_ALIAS         _IOWR(KBASE_IOCTL_TYPE, 21, union kbase_ioctl_mem_alias)
#define KBASE_IOCTL_CSF_VERSION_CHECK _IOWR(KBASE_IOCTL_TYPE, 52, struct kbase_ioctl_version_check)

#define BASE_MEM_PROT_CPU_RD        (1ull << 0)
#define BASE_MEM_PROT_CPU_WR        (1ull << 1)
#define BASE_MEM_PROT_GPU_RD        (1ull << 2)
#define BASE_MEM_PROT_GPU_WR        (1ull << 3)
#define BASE_MEM_COHERENT_LOCAL     (1ull << 11)
#define BASE_MEM_SAME_VA            (1ull << 13)
#define BASE_MEM_MAP_TRACKING_HANDLE (3ull << 12)
#define KBASE_MEM_FLAGS_RW          (0x204full | BASE_MEM_COHERENT_LOCAL)

static int alloc_bo(int fd, uint64_t pages, uint64_t *out_va, uint32_t **out_ptr) {
   union kbase_ioctl_mem_alloc req = {
      .in = {
         .va_pages = pages,
         .commit_pages = pages,
         .extension = 0,
         .flags = KBASE_MEM_FLAGS_RW,
      },
   };
   if (ioctl(fd, KBASE_IOCTL_MEM_ALLOC, &req) != 0) {
      printf("MEM_ALLOC failed: errno=%d (%s)\n", errno, strerror(errno));
      return -1;
   }
   void *p = mmap(NULL, pages * 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, (off_t)req.out.gpu_va);
   if (p == MAP_FAILED) {
      printf("mmap BO failed: errno=%d (%s)\n", errno, strerror(errno));
      return -1;
   }
   *out_va = (uint64_t)(uintptr_t)p;
   *out_ptr = (uint32_t *)p;
   return 0;
}

int main(void) {
   setvbuf(stdout, NULL, _IONBF, 0);
   int fd = open("/dev/mali0", O_RDWR | O_CLOEXEC);
   if (fd < 0) {
      printf("open /dev/mali0 failed: %d (%s)\n", errno, strerror(errno));
      return 1;
   }

   struct kbase_ioctl_version_check vc = {1, 0};
   if (ioctl(fd, KBASE_IOCTL_CSF_VERSION_CHECK, &vc) != 0) {
      printf("CSF_VERSION_CHECK failed: %d\n", errno);
      return 1;
   }
   printf("kbase CSF version: %u.%u\n", vc.major, vc.minor);

   struct kbase_ioctl_set_flags sf = {0};
   if (ioctl(fd, KBASE_IOCTL_SET_FLAGS, &sf) != 0) {
      printf("SET_FLAGS failed: %d\n", errno);
      return 1;
   }
   if (mmap(NULL, 4096, PROT_NONE, MAP_SHARED, fd, BASE_MEM_MAP_TRACKING_HANDLE) == MAP_FAILED) {
      printf("tracking page mmap failed: %d\n", errno);
      return 1;
   }

   uint64_t vaA = 0, vaB = 0, vaZ = 0;
   uint32_t *pA = NULL, *pB = NULL, *pZ = NULL;
   if (alloc_bo(fd, 16, &vaA, &pA) || alloc_bo(fd, 16, &vaB, &pB) || alloc_bo(fd, 16, &vaZ, &pZ))
      return 1;
   pA[0] = 0xAAAAAAAAu;
   pB[0] = 0xBBBBBBBBu;
   pZ[0] = 0x00000000u;
   printf("Allocated 64KiB BOs: vaA=0x%llx vaB=0x%llx vaZ=0x%llx\n",
          (unsigned long long)vaA, (unsigned long long)vaB, (unsigned long long)vaZ);

   /* Test 1: Mixed alias of boA (tile 0) + boB (tile 1) */
   struct kbase_mem_aliasing_info ai_mix[2] = {
      {.handle = vaA, .offset = 0, .length = 16},
      {.handle = vaB, .offset = 0, .length = 16},
   };
   union kbase_ioctl_mem_alias req1 = {
      .in = {
         .flags = BASE_MEM_PROT_GPU_RD | BASE_MEM_PROT_GPU_WR | BASE_MEM_PROT_CPU_RD | BASE_MEM_COHERENT_LOCAL,
         .stride = 16,
         .nents = 2,
         .aliasing_info = (uint64_t)(uintptr_t)ai_mix,
      },
   };
   if (ioctl(fd, KBASE_IOCTL_MEM_ALIAS, &req1) == 0) {
      printf("Test 1 ioctl OK: out_flags=0x%llx cookie=0x%llx va_pages=%llu\n",
             (unsigned long long)req1.out.flags, (unsigned long long)req1.out.gpu_va,
             (unsigned long long)req1.out.va_pages);
      uint32_t *m = mmap(NULL, 32 * 4096, PROT_READ, MAP_SHARED, fd, (off_t)req1.out.gpu_va);
      if (m != MAP_FAILED) {
         printf("Test 1 mmap OK: va=0x%llx (skipping CPU deref; kbase forbids CPU mmap fault on alias)\n",
                (unsigned long long)(uintptr_t)m);
         munmap(m, 32 * 4096);
      } else {
         printf("Test 1 mmap failed: errno=%d\n", errno);
      }
   } else {
      printf("Test 1 (mixed BO alias): FAIL errno=%d (%s)\n", errno, strerror(errno));
   }

   /* Test 2: Alias with handle=0 (hole) */
   struct kbase_mem_aliasing_info ai_hole[2] = {
      {.handle = vaA, .offset = 0, .length = 16},
      {.handle = 0, .offset = 0, .length = 16},
   };
   union kbase_ioctl_mem_alias req2 = {
      .in = {
         .flags = BASE_MEM_PROT_GPU_RD | BASE_MEM_PROT_GPU_WR | BASE_MEM_PROT_CPU_RD | BASE_MEM_COHERENT_LOCAL,
         .stride = 16,
         .nents = 2,
         .aliasing_info = (uint64_t)(uintptr_t)ai_hole,
      },
   };
   if (ioctl(fd, KBASE_IOCTL_MEM_ALIAS, &req2) == 0) {
      printf("Test 2 (handle=0 hole): PASS va_pages=%llu\n", (unsigned long long)req2.out.va_pages);
   } else {
      printf("Test 2 (handle=0 hole): REFUSED errno=%d (%s) -> must use zero_bo\n", errno, strerror(errno));
   }

   /* Test 3: Max nents limit */
   const unsigned sizes[] = {64, 256, 512, 1024, 2048, 4096};
   for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
      unsigned n = sizes[s];
      struct kbase_mem_aliasing_info *ai = calloc(n, sizeof(*ai));
      for (unsigned i = 0; i < n; i++)
         ai[i] = (struct kbase_mem_aliasing_info){.handle = (i & 1) ? vaB : vaZ, .offset = 0, .length = 16};
      union kbase_ioctl_mem_alias req3 = {
         .in = {
            .flags = BASE_MEM_PROT_GPU_RD | BASE_MEM_PROT_GPU_WR | BASE_MEM_PROT_CPU_RD | BASE_MEM_COHERENT_LOCAL,
            .stride = 16,
            .nents = n,
            .aliasing_info = (uint64_t)(uintptr_t)ai,
         },
      };
      if (ioctl(fd, KBASE_IOCTL_MEM_ALIAS, &req3) == 0) {
         void *m = mmap(NULL, (size_t)n * 16 * 4096, PROT_READ, MAP_SHARED, fd, (off_t)req3.out.gpu_va);
         printf("Test 3 (nents=%u, %u MiB): PASS (mmap=%s)\n", n, (n * 64) / 1024, m != MAP_FAILED ? "OK" : "FAIL");
         if (m != MAP_FAILED)
            munmap(m, (size_t)n * 16 * 4096);
      } else {
         printf("Test 3 (nents=%u): FAIL errno=%d (%s)\n", n, errno, strerror(errno));
         free(ai);
         break;
      }
      free(ai);
   }

   close(fd);
   return 0;
}

#define _GNU_SOURCE
#define VK_NO_PROTOTYPES
#include <dlfcn.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>

typedef PFN_vkVoidFunction (*PFN_GetInstProc)(VkInstance, const char *);

static const uint32_t spv_fill_comp[] = {
    0x07230203, 0x00010300, 0x0008000b, 0x0000001f, 0x00000000, 0x00020011, 0x00000001, 0x0006000b,
    0x00000001, 0x4c534c47, 0x6474732e, 0x3035342e, 0x00000000, 0x0003000e, 0x00000000, 0x00000001,
    0x0006000f, 0x00000005, 0x00000004, 0x6e69616d, 0x00000000, 0x0000000b, 0x00060010, 0x00000004,
    0x00000011, 0x00000010, 0x00000001, 0x00000001, 0x00030003, 0x00000002, 0x000001c2, 0x00040005,
    0x00000004, 0x6e69616d, 0x00000000, 0x00030005, 0x00000008, 0x00000069, 0x00080005, 0x0000000b,
    0x475f6c67, 0x61626f6c, 0x766e496c, 0x7461636f, 0x496e6f69, 0x00000044, 0x00040005, 0x00000012,
    0x4274754f, 0x00006675, 0x00050006, 0x00000012, 0x00000000, 0x61746164, 0x00000000, 0x00040005,
    0x00000014, 0x4274756f, 0x00006675, 0x00040047, 0x0000000b, 0x0000000b, 0x0000001c, 0x00040047,
    0x00000011, 0x00000006, 0x00000004, 0x00030047, 0x00000012, 0x00000002, 0x00040048, 0x00000012,
    0x00000000, 0x00000019, 0x00050048, 0x00000012, 0x00000000, 0x00000023, 0x00000000, 0x00030047,
    0x00000014, 0x00000019, 0x00040047, 0x00000014, 0x00000021, 0x00000000, 0x00040047, 0x00000014,
    0x00000022, 0x00000000, 0x00040047, 0x0000001e, 0x0000000b, 0x00000019, 0x00020013, 0x00000002,
    0x00030021, 0x00000003, 0x00000002, 0x00040015, 0x00000006, 0x00000020, 0x00000000, 0x00040020,
    0x00000007, 0x00000007, 0x00000006, 0x00040017, 0x00000009, 0x00000006, 0x00000003, 0x00040020,
    0x0000000a, 0x00000001, 0x00000009, 0x0004003b, 0x0000000a, 0x0000000b, 0x00000001, 0x0004002b,
    0x00000006, 0x0000000c, 0x00000000, 0x00040020, 0x0000000d, 0x00000001, 0x00000006, 0x0004002b,
    0x00000006, 0x00000010, 0x00000010, 0x0004001c, 0x00000011, 0x00000006, 0x00000010, 0x0003001e,
    0x00000012, 0x00000011, 0x00040020, 0x00000013, 0x0000000c, 0x00000012, 0x0004003b, 0x00000013,
    0x00000014, 0x0000000c, 0x00040015, 0x00000015, 0x00000020, 0x00000001, 0x0004002b, 0x00000015,
    0x00000016, 0x00000000, 0x0004002b, 0x00000006, 0x00000018, 0xcafe1234, 0x00040020, 0x0000001b,
    0x0000000c, 0x00000006, 0x0004002b, 0x00000006, 0x0000001d, 0x00000001, 0x0006002c, 0x00000009,
    0x0000001e, 0x00000010, 0x0000001d, 0x0000001d, 0x00050036, 0x00000002, 0x00000004, 0x00000000,
    0x00000003, 0x000200f8, 0x00000005, 0x0004003b, 0x00000007, 0x00000008, 0x00000007, 0x00050041,
    0x0000000d, 0x0000000e, 0x0000000b, 0x0000000c, 0x0004003d, 0x00000006, 0x0000000f, 0x0000000e,
    0x0003003e, 0x00000008, 0x0000000f, 0x0004003d, 0x00000006, 0x00000017, 0x00000008, 0x0004003d,
    0x00000006, 0x00000019, 0x00000008, 0x000500c6, 0x00000006, 0x0000001a, 0x00000018, 0x00000019,
    0x00060041, 0x0000001b, 0x0000001c, 0x00000014, 0x00000016, 0x00000017, 0x0003003e, 0x0000001c,
    0x0000001a, 0x000100fd, 0x00010038,
};

static uint32_t
find_mem_type(const VkPhysicalDeviceMemoryProperties *mp, uint32_t type_bits,
              VkMemoryPropertyFlags req)
{
   for (uint32_t i = 0; i < mp->memoryTypeCount; i++) {
      if ((type_bits & (1u << i)) &&
          (mp->memoryTypes[i].propertyFlags & req) == req)
         return i;
   }
   for (uint32_t i = 0; i < mp->memoryTypeCount; i++) {
      if (type_bits & (1u << i))
         return i;
   }
   return UINT32_MAX;
}

int
main(int argc, char **argv)
{
   setvbuf(stdout, NULL, _IONBF, 0);
   if (argc < 2) {
      fprintf(stderr, "Usage: %s <driver.so>\n", argv[0]);
      return 2;
   }
   const char *so = argv[1];

   void *dl = dlopen(so, RTLD_NOW | RTLD_LOCAL);
   if (!dl) {
      fprintf(stderr, "dlopen(%s) failed: %s\n", so, dlerror());
      return 2;
   }

   PFN_GetInstProc gipa = (PFN_GetInstProc)dlsym(dl, "vk_icdGetInstanceProcAddr");
   if (!gipa)
      gipa = (PFN_GetInstProc)dlsym(dl, "vkGetInstanceProcAddr");
   if (!gipa) {
      fprintf(stderr, "No vk_icdGetInstanceProcAddr / vkGetInstanceProcAddr in %s\n", so);
      dlclose(dl);
      return 2;
   }

   PFN_vkCreateInstance p_vkCreateInstance =
      (PFN_vkCreateInstance)gipa(VK_NULL_HANDLE, "vkCreateInstance");
   if (!p_vkCreateInstance) {
      fprintf(stderr, "Missing vkCreateInstance\n");
      dlclose(dl);
      return 2;
   }

   VkApplicationInfo app = {
      .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
      .pApplicationName = "r1_dlclose_probe",
      .apiVersion = VK_API_VERSION_1_3,
   };
   VkInstanceCreateInfo ici = {
      .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
      .pApplicationInfo = &app,
   };
   VkInstance inst = VK_NULL_HANDLE;
   VkResult r = p_vkCreateInstance(&ici, NULL, &inst);
   if (r != VK_SUCCESS) {
      app.apiVersion = VK_API_VERSION_1_1;
      r = p_vkCreateInstance(&ici, NULL, &inst);
   }
   if (r != VK_SUCCESS) {
      fprintf(stderr, "vkCreateInstance failed: %d\n", r);
      dlclose(dl);
      return 1;
   }

#define LI(fn) PFN_##fn p_##fn = (PFN_##fn)gipa(inst, #fn)
   LI(vkDestroyInstance);
   LI(vkEnumeratePhysicalDevices);
   LI(vkGetPhysicalDeviceMemoryProperties);
   LI(vkGetPhysicalDeviceQueueFamilyProperties);
   LI(vkCreateDevice);
   LI(vkGetDeviceProcAddr);
#undef LI

   uint32_t phys_cnt = 0;
   p_vkEnumeratePhysicalDevices(inst, &phys_cnt, NULL);
   if (phys_cnt == 0) {
      fprintf(stderr, "No physical devices\n");
      p_vkDestroyInstance(inst, NULL);
      dlclose(dl);
      return 1;
   }
   VkPhysicalDevice *phys_list = calloc(phys_cnt, sizeof(VkPhysicalDevice));
   p_vkEnumeratePhysicalDevices(inst, &phys_cnt, phys_list);
   VkPhysicalDevice phys = phys_list[0];
   free(phys_list);

   VkPhysicalDeviceMemoryProperties mp;
   p_vkGetPhysicalDeviceMemoryProperties(phys, &mp);

   uint32_t qf_cnt = 0;
   p_vkGetPhysicalDeviceQueueFamilyProperties(phys, &qf_cnt, NULL);
   VkQueueFamilyProperties *qfs = calloc(qf_cnt ? qf_cnt : 1, sizeof(VkQueueFamilyProperties));
   p_vkGetPhysicalDeviceQueueFamilyProperties(phys, &qf_cnt, qfs);
   uint32_t qfam = 0;
   for (uint32_t i = 0; i < qf_cnt; i++) {
      if ((qfs[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) ==
          (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) {
         qfam = i;
         break;
      }
   }
   free(qfs);

   float qp = 1.0f;
   VkDeviceQueueCreateInfo dqci = {
      .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
      .queueFamilyIndex = qfam,
      .queueCount = 1,
      .pQueuePriorities = &qp,
   };
   VkDevice dev = VK_NULL_HANDLE;
   r = p_vkCreateDevice(phys, &(VkDeviceCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
      .queueCreateInfoCount = 1,
      .pQueueCreateInfos = &dqci,
   }, NULL, &dev);
   if (r != VK_SUCCESS) {
      fprintf(stderr, "vkCreateDevice failed: %d\n", r);
      p_vkDestroyInstance(inst, NULL);
      dlclose(dl);
      return 1;
   }

#define LD(fn) PFN_##fn p_##fn = (PFN_##fn)p_vkGetDeviceProcAddr(dev, #fn)
   LD(vkDestroyDevice);
   LD(vkGetDeviceQueue);
   LD(vkDeviceWaitIdle);
   LD(vkQueueSubmit);
   LD(vkCreateFence);
   LD(vkDestroyFence);
   LD(vkWaitForFences);
   LD(vkAllocateMemory);
   LD(vkFreeMemory);
   LD(vkMapMemory);
   LD(vkUnmapMemory);
   LD(vkCreateBuffer);
   LD(vkDestroyBuffer);
   LD(vkGetBufferMemoryRequirements);
   LD(vkBindBufferMemory);
   LD(vkCreateShaderModule);
   LD(vkDestroyShaderModule);
   LD(vkCreateDescriptorSetLayout);
   LD(vkDestroyDescriptorSetLayout);
   LD(vkCreatePipelineLayout);
   LD(vkDestroyPipelineLayout);
   LD(vkCreateDescriptorPool);
   LD(vkDestroyDescriptorPool);
   LD(vkAllocateDescriptorSets);
   LD(vkUpdateDescriptorSets);
   LD(vkCreateComputePipelines);
   LD(vkDestroyPipeline);
   LD(vkCreateCommandPool);
   LD(vkDestroyCommandPool);
   LD(vkAllocateCommandBuffers);
   LD(vkFreeCommandBuffers);
   LD(vkBeginCommandBuffer);
   LD(vkEndCommandBuffer);
   LD(vkCmdBindPipeline);
   LD(vkCmdBindDescriptorSets);
   LD(vkCmdDispatch);
#undef LD

   VkQueue queue = VK_NULL_HANDLE;
   p_vkGetDeviceQueue(dev, qfam, 0, &queue);

   VkBuffer buf = VK_NULL_HANDLE;
   p_vkCreateBuffer(dev, &(VkBufferCreateInfo){
      .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
      .size = 64,
      .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
      .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
   }, NULL, &buf);
   VkMemoryRequirements mr;
   p_vkGetBufferMemoryRequirements(dev, buf, &mr);
   uint32_t mt = find_mem_type(&mp, mr.memoryTypeBits,
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
   VkDeviceMemory mem = VK_NULL_HANDLE;
   p_vkAllocateMemory(dev, &(VkMemoryAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
      .allocationSize = mr.size,
      .memoryTypeIndex = mt,
   }, NULL, &mem);
   p_vkBindBufferMemory(dev, buf, mem, 0);
   void *ptr = NULL;
   p_vkMapMemory(dev, mem, 0, 64, 0, &ptr);
   memset(ptr, 0, 64);

   VkDescriptorSetLayoutBinding bnd = {
      0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, NULL
   };
   VkDescriptorSetLayout dsl = VK_NULL_HANDLE;
   p_vkCreateDescriptorSetLayout(dev, &(VkDescriptorSetLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
      .bindingCount = 1,
      .pBindings = &bnd,
   }, NULL, &dsl);

   VkPipelineLayout pl = VK_NULL_HANDLE;
   p_vkCreatePipelineLayout(dev, &(VkPipelineLayoutCreateInfo){
      .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
      .setLayoutCount = 1,
      .pSetLayouts = &dsl,
   }, NULL, &pl);

   VkShaderModule sm = VK_NULL_HANDLE;
   p_vkCreateShaderModule(dev, &(VkShaderModuleCreateInfo){
      .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
      .codeSize = sizeof(spv_fill_comp),
      .pCode = spv_fill_comp,
   }, NULL, &sm);

   VkPipeline pipe = VK_NULL_HANDLE;
   p_vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &(VkComputePipelineCreateInfo){
      .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
      .stage = {
         .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
         .stage = VK_SHADER_STAGE_COMPUTE_BIT,
         .module = sm,
         .pName = "main",
      },
      .layout = pl,
   }, NULL, &pipe);

   VkDescriptorPoolSize dps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 };
   VkDescriptorPool dp = VK_NULL_HANDLE;
   p_vkCreateDescriptorPool(dev, &(VkDescriptorPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
      .maxSets = 1,
      .poolSizeCount = 1,
      .pPoolSizes = &dps,
   }, NULL, &dp);

   VkDescriptorSet ds = VK_NULL_HANDLE;
   p_vkAllocateDescriptorSets(dev, &(VkDescriptorSetAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
      .descriptorPool = dp,
      .descriptorSetCount = 1,
      .pSetLayouts = &dsl,
   }, &ds);

   VkDescriptorBufferInfo dbi = { buf, 0, 64 };
   p_vkUpdateDescriptorSets(dev, 1, &(VkWriteDescriptorSet){
      .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
      .dstSet = ds,
      .dstBinding = 0,
      .descriptorCount = 1,
      .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
      .pBufferInfo = &dbi,
   }, 0, NULL);

   VkCommandPool pool = VK_NULL_HANDLE;
   p_vkCreateCommandPool(dev, &(VkCommandPoolCreateInfo){
      .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
      .queueFamilyIndex = qfam,
   }, NULL, &pool);

   VkCommandBuffer cb = VK_NULL_HANDLE;
   p_vkAllocateCommandBuffers(dev, &(VkCommandBufferAllocateInfo){
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
      .commandPool = pool,
      .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
      .commandBufferCount = 1,
   }, &cb);

   p_vkBeginCommandBuffer(cb, &(VkCommandBufferBeginInfo){
      .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
      .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
   });
   p_vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipe);
   p_vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds, 0, NULL);
   p_vkCmdDispatch(cb, 1, 1, 1);
   p_vkEndCommandBuffer(cb);

   VkFence fence = VK_NULL_HANDLE;
   p_vkCreateFence(dev, &(VkFenceCreateInfo){ .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }, NULL, &fence);

   r = p_vkQueueSubmit(queue, 1, &(VkSubmitInfo){
      .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
      .commandBufferCount = 1,
      .pCommandBuffers = &cb,
   }, fence);
   VkResult wr = (r == VK_SUCCESS) ? p_vkWaitForFences(dev, 1, &fence, VK_TRUE, 5000000000ull) : r;

   uint32_t *u = (uint32_t *)ptr;
   uint32_t val0 = u[0];
   bool ok = (r == VK_SUCCESS && wr == VK_SUCCESS);
   for (uint32_t i = 0; i < 16 && ok; i++) {
      if (u[i] != (0xCAFE1234u ^ i))
         ok = false;
   }

   VkResult idle_r = p_vkDeviceWaitIdle(dev);
   p_vkDestroyFence(dev, fence, NULL);
   p_vkFreeCommandBuffers(dev, pool, 1, &cb);
   p_vkDestroyCommandPool(dev, pool, NULL);
   p_vkDestroyDescriptorPool(dev, dp, NULL);
   p_vkDestroyPipeline(dev, pipe, NULL);
   p_vkDestroyShaderModule(dev, sm, NULL);
   p_vkDestroyPipelineLayout(dev, pl, NULL);
   p_vkDestroyDescriptorSetLayout(dev, dsl, NULL);
   p_vkUnmapMemory(dev, mem);
   p_vkDestroyBuffer(dev, buf, NULL);
   p_vkFreeMemory(dev, mem, NULL);

   p_vkDestroyDevice(dev, NULL);
   p_vkDestroyInstance(inst, NULL);
   int dl_rc = dlclose(dl);

   if (!ok || idle_r != VK_SUCCESS || dl_rc != 0) {
      fprintf(stderr, "FAIL: r1_dlclose_probe %s (submit=%d wait=%d idle=%d val0=0x%08x dlclose=%d)\n",
              so, r, wr, idle_r, val0, dl_rc);
      return 1;
   }
   printf("PASS: r1_dlclose_probe %s (submit=%d wait=%d idle=%d dlclose=%d)\n",
          so, r, wr, idle_r, dl_rc);
   exit(0);
}

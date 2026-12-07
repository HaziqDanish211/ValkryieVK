#include <stdio.h>
#include <stdlib.h>
#include <vulkan/vulkan.h>

static int
check_result(const char *operation, VkResult result)
{
   if (result == VK_SUCCESS)
      return 0;

   fprintf(stderr, "%s failed: VkResult %d\n", operation, result);
   return 1;
}

int
main(void)
{
   VkApplicationInfo app_info = {
      .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
      .pApplicationName = "ValkyrieVK G57 probe",
      .apiVersion = VK_API_VERSION_1_0,
   };
   VkInstanceCreateInfo create_info = {
      .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
      .pApplicationInfo = &app_info,
   };
   VkInstance instance;
   VkResult result = vkCreateInstance(&create_info, NULL, &instance);
   if (check_result("vkCreateInstance", result))
      return EXIT_FAILURE;

   uint32_t device_count = 0;
   result = vkEnumeratePhysicalDevices(instance, &device_count, NULL);
   if (check_result("vkEnumeratePhysicalDevices(count)", result) ||
       device_count == 0) {
      if (device_count == 0)
         fprintf(stderr, "No Vulkan physical devices were enumerated.\n");
      vkDestroyInstance(instance, NULL);
      return EXIT_FAILURE;
   }

   VkPhysicalDevice *devices = calloc(device_count, sizeof(*devices));
   if (!devices) {
      fprintf(stderr, "Could not allocate physical-device list.\n");
      vkDestroyInstance(instance, NULL);
      return EXIT_FAILURE;
   }

   result = vkEnumeratePhysicalDevices(instance, &device_count, devices);
   if (check_result("vkEnumeratePhysicalDevices(list)", result)) {
      free(devices);
      vkDestroyInstance(instance, NULL);
      return EXIT_FAILURE;
   }

   for (uint32_t i = 0; i < device_count; i++) {
      VkPhysicalDeviceProperties properties;
      vkGetPhysicalDeviceProperties(devices[i], &properties);
      printf("deviceName: %s\n", properties.deviceName);
      printf("vendorID: 0x%04x\n", properties.vendorID);
      printf("deviceID: 0x%08x\n", properties.deviceID);
      printf("apiVersion: %u.%u.%u\n",
             VK_VERSION_MAJOR(properties.apiVersion),
             VK_VERSION_MINOR(properties.apiVersion),
             VK_VERSION_PATCH(properties.apiVersion));
      printf("driverVersionRaw: %u\n", properties.driverVersion);
   }

   free(devices);
   vkDestroyInstance(instance, NULL);
   return EXIT_SUCCESS;
}

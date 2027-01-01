// Copyright Leon Freist
// Author Leon Freist <freist@informatik.uni-freiburg.de>

#include "hwinfo/platform.h"

#ifdef HWINFO_APPLE

#include <string>
#include <cstdio>
#include <vector>
#include <sys/sysctl.h>
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>

#include "hwinfo/gpu.h"

namespace hwinfo {

long long get_system_ram_total() {
  long long total = 0;
  size_t size = sizeof(total);
  if(sysctlbyname("hw.memsize", &total, &size, nullptr, 0) != 0) {
    return 0;
  }
  return total;
}

long long cfprop_to_number(io_registry_entry_t entry, CFStringRef key) {
  CFTypeRef prop = IORegistryEntrySearchCFProperty(
      entry, kIOServicePlane, key, kCFAllocatorDefault,
      kIORegistryIterateRecursively | kIORegistryIterateParents);

  if (!prop) return 0;

  long long value = 0;
  if (CFGetTypeID(prop) == CFDataGetTypeID()) {
    CFDataRef data = static_cast<CFDataRef>(prop);
    size_t bytes = std::min<size_t>(CFDataGetLength(data), sizeof(value));
    std::memcpy(&value, CFDataGetBytePtr(data), bytes);
  } else if (CFGetTypeID(prop) == CFNumberGetTypeID()) {
    CFNumberGetValue(static_cast<CFNumberRef>(prop), kCFNumberSInt64Type, &value);
  }

  CFRelease(prop);
  return value;
}

// _____________________________________________________________________________________________________________________
std::vector<GPU> getAllGPUs() {
  std::vector<GPU> gpus{};
  CFMutableDictionaryRef matchDict = IOServiceMatching("IOAccelerator");
  if(!matchDict) return gpus;

  io_iterator_t iterator = IO_OBJECT_NULL;
  if(IOServiceGetMatchingServices(kIOMainPortDefault, matchDict, &iterator) != KERN_SUCCESS) {
    return gpus;
  }

  io_registry_entry_t device = IO_OBJECT_NULL;
  int i = 0;
  while((device = IOIteratorNext(iterator)) != IO_OBJECT_NULL) {
    GPU gpu;
    char buffer[10];
    int vendor_id = cfprop_to_number(device, CFSTR("vendor-id"));
    int device_id = cfprop_to_number(device, CFSTR("device-id"));
  
    gpu._id = i++;
    std::snprintf(buffer, sizeof(buffer), "0x%04X", vendor_id);
    gpu._vendor_id = buffer;
    std::snprintf(buffer, sizeof(buffer), "0x%04X", device_id);
    gpu._device_id = buffer;

    if(vendor_id == 0x106B) {
      gpu._vendor = "Apple";
    }
    else if(vendor_id == 0x10DE) {
      gpu._vendor = "NVIDIA";
    } 
    else if (vendor_id == 0x1002 || vendor_id == 0x1022) {
      gpu._vendor = "AMD";
    }
    else if (vendor_id == 0x8086) {
      gpu._vendor = "Intel";
    }
    else {
      gpu._vendor = "Unknown";
    }

    long long vram_mb = cfprop_to_number(device, CFSTR("VRAM,totalMB"));
    gpu._dedicated_memory_Bytes = vram_mb * 1024 * 1024;
    if(vendor_id == 0x106B || vendor_id == 0x8086) {
      gpu._shared_memory_Bytes = get_system_ram_total();
    }

    gpus.push_back(gpu);
    IOObjectRelease(device);
  }

  IOObjectRelease(iterator);
  return gpus;
}

}  // namespace hwinfo

#endif  // HWINFO_APPLE
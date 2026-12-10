/* Host backend for the CPU2 FX prototype: the device-test backend plus the FX entry. Include before dreams.cpp.
 * Test hooks: fx_fault_mode 1 = the worker runs the whole job (states advance) and then reports failure (accepted-and-failed);
 *             fx_fault_mode 2 = the descriptor is tampered with after submission, the worker's checksum/validity test rejects it before any state is touched. */
#pragma once
#include "mix_pipeline_device_test_backend.h"
extern "C" void md_fx_device_job_host(void*);
static std::atomic<int> fx_fault_mode{0};static std::atomic<unsigned> fx_fault_hits{0};
static unsigned fx_fault_pre_head=0,fx_fault_job_n=0;static bool fx_fault_seen=false;
static unsigned (*fx_probe_echo_head_hook)()=nullptr; // set by the fault probe only
static void fx_device_entry(void *p){
 device_core=1;
 if(fx_fault_mode.load()){fx_fault_pre_head=fx_probe_echo_head_hook?fx_probe_echo_head_hook():0;fx_fault_job_n=*(unsigned*)((char*)p+4);fx_fault_seen=true;if(fx_fault_mode.load()==2)*(unsigned*)((char*)p+4)^=1u;}
 md_fx_device_job_host(p);
 if(fx_fault_mode.load()==1){device_bad=1;fx_fault_hits++;}
 device_core=0;
}
extern "C" int md_fx_worker_submit_device(void *p){if(!device_on)return 0;device_bad=0;return md_mix_worker_submit(fx_device_entry,p);}

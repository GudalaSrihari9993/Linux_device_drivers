#include<linux/module.h>
#include<linux/platform_device.h>
#include "platform.h"

//pcdev_release function
void pcdev_release(struct device *dev)
{
    pr_info("device released-device\n"); //it will invoke the moment when the device will removed from device
}


//1)create private data for 2 platform devices

struct pcdev_platform_data pcdev_pdata[4]=
{
      [0] = {.size = 512, .perm = RDWR, .serial_number="PCDEVABC1111"},  //devie 1 private data
      [1] = {.size = 1024, .perm = RDWR, .serial_number="PCDEVXYZ2222"},  // device 2 private data
      [2] = {.size = 1024, .perm = RDWR, .serial_number="PCDEVXYZ3333"},  // device 2 private data
      [3] = {.size = 512, .perm = RDWR, .serial_number="PCDEVXYZ4444"},  // device 2 private data
};


//2).create 2 platform devices 
//created 2 more platform devices at 82th session to register all devices in one shot

struct platform_device platform_pcdev_1={     //device 1 data
    
	.name = "pcdev_A1x",
	.id = 1,
	.dev = {
	      .platform_data = &pcdev_pdata[0],
	      .release = pcdev_release
	},

};

struct platform_device platform_pcdev_2={     //device 2 data

	.name = "pcdev_B1x",
	.id = 2,
	.dev = {
	
		.platform_data = &pcdev_pdata[1],
	        .release = pcdev_release
	},

};
struct platform_device platform_pcdev_3={     //device 1 data
    
	.name = "pcdev_C1x",
	.id = 3,
	.dev = {
	      .platform_data = &pcdev_pdata[2],
	      .release = pcdev_release
	},

};
struct platform_device platform_pcdev_4={     //device 1 data
    
	.name = "pcdev_D1x",
	.id = 4,
	.dev = {
	      .platform_data = &pcdev_pdata[3],
	      .release = pcdev_release
	},

};
struct platform_device *platform_pcdevs[]=
{
       &platform_pcdev_1,
       &platform_pcdev_2,
       &platform_pcdev_3,
       &platform_pcdev_4,
};
static int __init pcdev_platform_init(void)
{
        /* instead of using this lines of code you can use this below code */
        //register platform device
	//platform_device_register(&platform_pcdev_1);   //device 1 registration
	//platform_device_register(&platform_pcdev_2);   //device 2 registration
	
	platform_add_devices(platform_pcdevs,ARRAY_SIZE(platform_pcdevs) );
	
	
	pr_info("Device setup module loaded\n");
	return 0;

}
static void __exit pcdev_platform_exit(void)
{

  platform_device_unregister(&platform_pcdev_1);

  platform_device_unregister(&platform_pcdev_2);
  
  platform_device_unregister(&platform_pcdev_3);
    
  platform_device_unregister(&platform_pcdev_4);
  
  pr_info("Device setup module unloaded\n");
  
  
}

module_init(pcdev_platform_init);
module_exit(pcdev_platform_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("SRIHARI");
MODULE_DESCRIPTION("module ro register platform devices");
MODULE_INFO(board,"BeagleBone Black Rev A5");

#include<linux/module.h>
#include<linux/fs.h>
#include<linux/cdev.h>
#include<linux/device.h>
#include<linux/kdev_t.h>
#include<linux/uaccess.h>
#include<linux/platform_device.h>
#include "platform.h"
#include<linux/slab.h>
#include<linux/mod_devicetable.h>

#define MAX_DEVICES 10


enum pcdev_names
{
    PCDEVA1X,
    PCDEVB1X,
    PCDEVC1X,
    PCDEVD1X  
};

struct device_config
{
    int config_item1;
    int config_item2;
};
struct device_config pcdev_config[]=
{
     [PCDEVA1X] = {.config_item1 = 60, .config_item2 = 20},
     [PCDEVB1X] = {.config_item1 = 70, .config_item2 = 30},
     [PCDEVC1X] = {.config_item1 = 80, .config_item2 = 40},
     [PCDEVD1X] = {.config_item1 = 90, .config_item2 = 50}
};




/* Device private data structure */
/* we will allocate memory dynamically */
struct pcdev_private_data
{
    struct pcdev_platform_data pdata;
    char *buffer;  //to store data
    dev_t dev_num;  //to store device number
    struct cdev cdev;
    
};
//Driver private structure
struct pcdrv_private_data
{
      int totaldevices;
      dev_t device_num_base;
      struct class *class_pcd;
      struct device *device_pcd;
};

struct pcdrv_private_data pcdrv_data;

loff_t pcd_lseek(struct file *filp, loff_t offset, int whence)
{

    
    return 0;   
}	
ssize_t pcd_read(struct file *filp, char __user *buff, size_t count, loff_t *f_pos)
{

      
       
   return 0;	
       
}

ssize_t pcd_write(struct file *filp, const char __user *buff, size_t count, loff_t *f_pos)
{

       
    return -ENOMEM;
       
}


int check_permission(int dev_perm, int access_mode)
{
       
	if(dev_perm==RDWR)
	{
	      return 0;
	}
	if( (dev_perm==RDONLY) && ( (access_mode & FMODE_READ) &&  !(access_mode & FMODE_WRITE)))
	{
	    return 0;
	}
	if( (dev_perm==WRONLY) && ( (access_mode & FMODE_WRITE) &&  !(access_mode & FMODE_READ)))
	{
	    return 0;
	}
	
	return -EPERM;
}

int pcd_open(struct inode *inode, struct file *filp)
{
        
	return 0;
}

int pcd_release(struct inode *inode, struct file *filp)
{
        pr_info("release was successful\n");
	return 0;
}


/* File operations structure */
struct file_operations pcd_fops=
{
     .open = pcd_open,
     .read = pcd_read,
     .write = pcd_write,
     .llseek = pcd_lseek,
     .release = pcd_release,
     .owner = THIS_MODULE,
};

/* gets called when matched device is found */
int pcd_platform_driver_probe(struct platform_device *pdev)
{
      int ret;
 
      struct pcdev_private_data *dev_data; //device data structure pointer variable 
      /*
             struct pcdev_private_data
	     {
    		 struct pcdev_platform_data pdata;
    		 char *buffer;  //to store data
   		 dev_t dev_num;  //to store device number
   		 struct cdev cdev;
    
	     };
      */
       
      struct pcdev_platform_data *pdata;
      /*
      		struct pcdev_platform_data
		{
     			int size;
     			int perm;
     			const char *serial_number;
		};
      
      */
      
      pr_info("A Device is detected\n");
       
    /* 1. get the platform data */
      //pdata = pdev->dev.platform_data; 
      pdata = (struct pcdev_platform_data*)dev_get_platdata(&pdev->dev);
      if(!pdata)
      {
          pr_info("No platform data available");
          ret = -EINVAL ;
          goto out;
      }
    
    /* 2. Dynamically allocate the memory for device private data */
        //dev_data = kzalloc(sizeof(*dev_data),GFP_KERNEL);
        dev_data = devm_kzalloc(&pdev->dev, sizeof(*dev_data),GFP_KERNEL);
        if(!dev_data)
        {
        	pr_info("Cannot allocate memory \n");
        	ret = -ENOMEM;
        	goto out;
        }
        
        //due to devm_kzalloc the kernel will autom automatically release the memory  
        
        //IMPORTANT
        /*save the device private data pointer in platform_device structure */
        dev_set_drvdata(&pdev->dev,dev_data);
        
        dev_data->pdata.size = pdata->size;
        dev_data->pdata.perm = pdata->perm;
        dev_data->pdata.serial_number = pdata->serial_number;
        
        pr_info("device serial number = %s\n",dev_data->pdata.serial_number);
        pr_info("device size = %d\n",dev_data->pdata.size);
        pr_info("device permission = %d\n",dev_data->pdata.perm);
        
        pr_info("Config item 1 = %d\n", pcdev_config[pdev->id_entry->driver_data].config_item1);
        
        pr_info("Config item 2 = %d\n", pcdev_config[pdev->id_entry->driver_data].config_item2);
    
    /* 3.Dynamically allocate the memory for the device buffer using size information from the platform data  */
    
      //dev_data->buffer=kzalloc(dev_data->pdata.size,GFP_KERNEL);
      dev_data->buffer=devm_kzalloc(&pdev->dev,dev_data->pdata.size,GFP_KERNEL);
      if(!dev_data->buffer)
      {
          pr_info("Cannot allocate memory\n");
          ret = -ENOMEM;
          goto dev_data_free;
       
      }
    
    /* 4. get the device number  */
       dev_data->dev_num = pcdrv_data.device_num_base + pdev->id;
       /*
          for example device base is (240,0) and id is 1,2
          dev_num = (240,0) + 1 && (240,0) + 2
          then dev_num for device_1 is (240,1)
               dev_num for device_2 is (240,2)
       */
    
    /* 5.Do cdev init and cdev add  */
       //CDEV_INIT
       cdev_init(&dev_data->cdev,&pcd_fops);
    
       //CDEV_ADD

   dev_data->cdev.owner=THIS_MODULE;  //initiating owner member of CDEV structure 
   ret=cdev_add(&dev_data->cdev,dev_data->dev_num,1);
   if(ret<0)
   {
       pr_err("CDEV add failed\n");
       goto buffer_freed;
   
   }
   	
    
    /* 6.create device file for the detected platform device  */
    pcdrv_data.device_pcd = device_create(pcdrv_data.class_pcd,NULL,dev_data->dev_num,NULL,"pcdev_%d",pdev->id);
   if(IS_ERR(pcdrv_data.device_pcd))   //here I am checking pointer is error or not 
   {
    	pr_err("Device creation failed\n");
    	ret=PTR_ERR(pcdrv_data.device_pcd);  //here I am converting pointer to integer
    	goto cdev_del;
    	
   }
    
    pcdrv_data.totaldevices++;

    pr_info(" the probe was successful\n");
    return 0;
    
    /* 7. Error handling */
    
cdev_del:
	cdev_del(&dev_data->cdev);
buffer_freed:
	devm_kfree(&pdev->dev, dev_data->buffer);
dev_data_free:
	devm_kfree(&pdev->dev, dev_data);
out: 
	pr_info("Device probe failed\n");
	return ret;
	
}
/* gets called when the device is removed from the system */
int pcd_platform_driver_remove(struct platform_device *pdev)
{
     struct pcdev_private_data *dev_data = dev_get_drvdata(&pdev->dev);
     

   /* 1.Remove a device that was created with device_ceate()  */
        device_destroy(pcdrv_data.class_pcd,dev_data->dev_num);
        
   
   /* 2.Remove cdev entry with system */
       cdev_del(&dev_data->cdev);
   
   /* 3.Free the memory held by the device */
     // kfree(dev_data->buffer);
     // kfree(dev_data);
      
      pcdrv_data.totaldevices--;
   
    pr_info(" A device is removed\n");
    return 0;

}


//create a platform device table arraay to store list of ids of platform devices
struct platform_device_id pcdevs_ids[]=
{
         [0] = {.name = "pcdev_A1x", .driver_data = PCDEVA1X},
         [1] = {.name = "pcdev_B1x", .driver_data = PCDEVB1X},
         [2] = {.name = "pcdev_C1x", .driver_data = PCDEVC1X},
         [3] = {.name = "pcdev_D1x", .driver_data = PCDEVD1X}
};


//platform driver structure initialisation
struct platform_driver pcd_platform_driver=
{
        .probe = pcd_platform_driver_probe,
        .remove = pcd_platform_driver_remove,
        .id_table = pcdevs_ids,
        //when you used id table, driver will not use device name to match the device 
        .driver = {
             .name = "pseudo_char_device"
        }
};

//INIT function
static int __init pcd_platform_driver_init(void)
{

       int ret;
       
    /* 1. Dynamically allocate a device number for MAX_DEVICES */
       ret = alloc_chrdev_region(&pcdrv_data.device_num_base,0,MAX_DEVICES,"pcdevs");
       if(ret<0)
       {
        pr_err("Alloc Char dev failed\n");   
        return ret;
       }
       
       /*
       i = 0  --> 510:0
       i = 1  --> 510:1
       i = 2  --> 510:2
       i = 3  --> 510:3
       */

    /* 2. Create device class under /sys/class/ */
       pcdrv_data.class_pcd=class_create(THIS_MODULE,"pcd_class");
       if(IS_ERR(pcdrv_data.class_pcd))   //here I am checking pointer is error or not 
       {
    	pr_err("class creation failed\n");
    	ret=PTR_ERR(pcdrv_data.class_pcd);  //here I am converting pointer to integer
    	unregister_chrdev_region(pcdrv_data.device_num_base,MAX_DEVICES);
    	
    	return ret;
    	
       }
    
    /* 3.Register a platform driver  */
    platform_driver_register(&pcd_platform_driver);
    
    pr_info("pcd platform driver loaded\n");
    return 0;
     
 
}
//EXIT function
static void __exit pcd_platform_driver_cleanup(void)
{
    /* 1. Unregister the platform driver*/
    platform_driver_unregister(&pcd_platform_driver);
    pr_info("pcd platform driver unloaded\n");
    
    /* 2. class destroy*/
    class_destroy(pcdrv_data.class_pcd);
    
    
    /* 3. Unregister device numbers for MAX_NUMBERS */ 
    unregister_chrdev_region(pcdrv_data.device_num_base,MAX_DEVICES);
    pr_info("modules unloaded\n");
}
module_init(pcd_platform_driver_init);
module_exit(pcd_platform_driver_cleanup);

MODULE_LICENSE("GPL");  
MODULE_AUTHOR("SRIHARI");
MODULE_DESCRIPTION("A simple pseudo character platform driver handles 'n' devices");
MODULE_INFO(board,"BeagleBone Black Rev A5");


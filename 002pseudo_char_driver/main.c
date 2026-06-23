#include<linux/module.h>
#include<linux/fs.h>
#include<linux/cdev.h>
#include<linux/device.h>
#include<linux/kdev_t.h>
#include<linux/uaccess.h>
//pseudo device's memory 
#define DEV_MEM_SIZE 512

/*pseudo device memory*/
char device_buffer[DEV_MEM_SIZE]; //read and right operations will done by this      

/* this holds device number*/
dev_t device_number;

/*create cdev variable */
struct cdev pcd_cdev;

/* create class */
struct class *class_pcd;

/* create device */
struct device *device_pcd;

loff_t pcd_lseek(struct file *filp, loff_t offset, int whence)
{
      loff_t temp;
      
      pr_info("lseek requested \n");
      pr_info("current value of the  file position = %lld\n",filp->f_pos);
      
      switch(whence)
      {
          case SEEK_SET:
                 if( (offset>DEV_MEM_SIZE) || (offset<0))
                 	return -EINVAL;
                 filp->f_pos = offset;
          break;
          case SEEK_CUR:
          	 temp = filp->f_pos + offset;
          	 if( (temp>DEV_MEM_SIZE) || (temp<0))
          	 	return -EINVAL;
          	 filp->f_pos=temp;
          break;
          case SEEK_END:
                temp = DEV_MEM_SIZE + offset;
                if( (temp>DEV_MEM_SIZE) || (temp<0) )
                      return -EINVAL;
                filp->f_pos=temp;
          break;
          default:
                 return -EINVAL;
          
      }
      pr_info("New value of the file position = %lld\n",filp->f_pos);
      return filp->f_pos;
      
      

}
	
	
ssize_t pcd_read(struct file *filp, char __user *buff, size_t count, loff_t *f_pos)
{
       pr_info("read requested for %zu bytes \n",count);
       pr_info("Current file position before reading  %lld\n",*f_pos);
       
       /*Adjust the count */
        if((*f_pos+count)>DEV_MEM_SIZE)
        	count = DEV_MEM_SIZE - *f_pos;  //here we are adjusting to maximum size of buffer
       
       /*
          here adjusting means 
          ex: count=513
              f_op=0 then 
              count = 512-0 = 512 bytes
       */
       
       /*copy to user */
       if(copy_to_user(buff,&device_buffer[*f_pos],count))
       {
           return -EFAULT;
       }
       
       /* update the current file position */
       *f_pos = *f_pos + count;
       
       pr_info("number of bytes successfully read = %zu\n",count);
       pr_info("Updated file position = %lld\n",*f_pos);
       
       /*return number of bytes have been successfully read */
       return count;
       
}

ssize_t pcd_write(struct file *filp, const char __user *buff, size_t count, loff_t *f_pos)
{
        pr_info("write requested for %zu bytes \n",count);
        pr_info("Current file position before writting  %lld\n",*f_pos);
       
       /*Adjust the count */
        if((*f_pos+count)>DEV_MEM_SIZE)
        	count = DEV_MEM_SIZE - *f_pos;  //here we are adjusting to maximum size of buffer
       
       /*
          here adjusting means 
          ex: count=513
              f_op=0 then 
              count = 512-0 = 512 bytes
       */
        
        if(!count)
        {
                pr_info("no space left on the device\n");
        	return -ENOMEM;
        }
       
       /*copy from user */
       if(copy_from_user(&device_buffer[*f_pos],buff,count))
       {
           return -EFAULT;
       }
       
       /* update the current file position */
       *f_pos = *f_pos + count;
       
       pr_info("number of bytes successfully write = %zu\n",count);
       pr_info("Updated file position = %lld\n",*f_pos);
       
       /*return number of bytes have been successfully written */
       return count;
}

int pcd_open(struct inode *inode, struct file *filp)
{
        pr_info("open was successful\n");
	return 0;

}

int pcd_release(struct inode *inode, struct file *filp)
{
        pr_info("close was successful\n");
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

static int __init pcd_driver_init(void)
{
     int ret;

    /* 1.Dynamically allocate a device number */
   ret = alloc_chrdev_region(&device_number,0,1,"pcd_devices");
   if(ret<0)
        goto out;
   
   pr_info("%s : Device Number  <Major>:<minor> = %d:%d",__func__,MAJOR(device_number),MINOR(device_number));
   
   
   /*2.initiate the CDEV structure with fops */
   cdev_init(&pcd_cdev,&pcd_fops);
   
   
   
   /*3.register a device (cdev) structure with VFS */
   pcd_cdev.owner=THIS_MODULE;  //initiating owner member of CDEV structure 
   ret=cdev_add(&pcd_cdev,device_number,1);
   if(ret<0)
   	goto unreg_chardev;
   	
   	
   /* 4. create device class under /sys/class/ */
   class_pcd=class_create(THIS_MODULE,"pcd_class");
   if(IS_ERR(class_pcd))   //here I am checking pointer is error or not 
   {
    	pr_err("class creation failed\n");
    	ret=PTR_ERR(class_pcd);  //here I am converting pointer to integer
    	goto cdev_del;
    	
   }
   
  
   /* 5.device file creation (orpopulate the sysfs class) populate the sysfs with device information */
   device_pcd = device_create(class_pcd,NULL,device_number,NULL,"pcd");
   if(IS_ERR(device_pcd))   //here I am checking pointer is error or not 
   {
    	pr_err("Device creation failed\n");
    	ret=PTR_ERR(device_pcd);  //here I am converting pointer to integer
    	goto class_del;
    	
   }
     
     pr_info("module init was successful\n");
     
   
   return 0;
class_del:
	class_destroy(class_pcd);	
	  
cdev_del:
	cdev_del(&pcd_cdev);
	 
unreg_chardev :
 	unregister_chrdev_region(device_number,1);
   
out: 
 	return ret;
 
}
static void __exit pcd_driver_cleanup(void)
{
    /*remove the calss*/
    device_destroy(class_pcd,device_number); 
    
    /*destroy class structure*/
     class_destroy(class_pcd);
    
    /*Removce CDEV registration with kernel VFS */
    cdev_del(&pcd_cdev);
    
    /*unregister the a raneg of devices */
    unregister_chrdev_region(device_number,1);
    pr_info("modules unloaded\n");

}
module_init(pcd_driver_init);
module_exit(pcd_driver_cleanup);

MODULE_LICENSE("GPL");  
MODULE_AUTHOR("SRIHARI");
MODULE_DESCRIPTION("A simple pseudo hello world kernel module");
MODULE_INFO(board,"BeagleBone Black Rev A5");

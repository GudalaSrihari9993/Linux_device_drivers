#include<linux/module.h>
#include<linux/fs.h>
#include<linux/cdev.h>
#include<linux/device.h>
#include<linux/kdev_t.h>
#include<linux/uaccess.h>

#define NO_OF_DEVICES 4

//pseudo device's memory 
#define MEM_SIZE_MAX_PCDEV1 1024
#define MEM_SIZE_MAX_PCDEV2 1024
#define MEM_SIZE_MAX_PCDEV3 1024
#define MEM_SIZE_MAX_PCDEV4 1024

/*pseudo device memory*/
//read and right operations will done by this
char device_buffer_pcdev1[MEM_SIZE_MAX_PCDEV1];
char device_buffer_pcdev2[MEM_SIZE_MAX_PCDEV2];
char device_buffer_pcdev3[MEM_SIZE_MAX_PCDEV3];
char device_buffer_pcdev4[MEM_SIZE_MAX_PCDEV4];  

/*Device Private data  */
struct pcdev_private_data
{
    char *buffer;
    unsigned size;
    const char *serial_number;
    int param;
    struct cdev cdev;
    
};

#define RDONLY 0x01
#define WRONLY 0X10
#define RDWR   0x11


/* Driver private data structure */
struct pcdrv_private_data
{
    int total_devices;
    
    /* this holds device number*/
    dev_t device_number;
    
    /* create class */
    struct class *class_pcd;

    /* create device */
    struct device *device_pcd;
    
    struct pcdev_private_data pcdev_data[NO_OF_DEVICES];
};     

/*Driver private data */
//creating private driver data variable 
struct pcdrv_private_data pcdrv_data=  
{
     .total_devices = NO_OF_DEVICES,
     .pcdev_data = {
     		[0]={
     		       .buffer = device_buffer_pcdev1,
     		        .size = MEM_SIZE_MAX_PCDEV1,
     		        .serial_number = "PCEDEV1XYZ123",
     		        .param = RDONLY, //RDONLY
     		    },
     		 [1]={
     		       .buffer = device_buffer_pcdev2,
     		        .size = MEM_SIZE_MAX_PCDEV2,
     		        .serial_number = "PCEDEV2XYZ123",
     		        .param = WRONLY, //WRONLY
     		    },
     		 [2]={
     		       .buffer = device_buffer_pcdev3,
     		        .size = MEM_SIZE_MAX_PCDEV3,
     		        .serial_number = "PCEDEV3XYZ123",
     		        .param = RDWR, //RDWR
     		    },
     		 [3]={
     		       .buffer = device_buffer_pcdev4,
     		        .size = MEM_SIZE_MAX_PCDEV4,
     		        .serial_number = "PCEDEV4XYZ123",
     		        .param = RDWR, //RDWR
     		    }
     		  }
     
};



loff_t pcd_lseek(struct file *filp, loff_t offset, int whence)
{

    struct pcdev_private_data *pcdev_data = (struct pcdev_private_data*)filp->private_data;
      
      int max_size = pcdev_data->size;

      loff_t temp;
      
      pr_info("lseek requested \n");
      pr_info("current value of the  file position = %lld\n",filp->f_pos);
      
      switch(whence)
      {
          case SEEK_SET:
                 if( (offset>max_size) || (offset<0))
                 	return -EINVAL;
                 filp->f_pos = offset;
          break;
          case SEEK_CUR:
          	 temp = filp->f_pos + offset;
          	 if( (temp>max_size) || (temp<0))
          	 	return -EINVAL;
          	 filp->f_pos=temp;
          break;
          case SEEK_END:
                temp = max_size + offset;
                if( (temp>max_size) || (temp<0) )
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

      struct pcdev_private_data *pcdev_data = (struct pcdev_private_data*)filp->private_data;//typecaste is required as private_data is a void pointer 
       
      
      int max_size = pcdev_data->size;
      

       pr_info("read requested for %zu bytes \n",count);
       pr_info("Current file position before reading  %lld\n",*f_pos);
       
       /*Adjust the count */
        if((*f_pos+count)>max_size)
        	count = max_size - *f_pos;  //here we are adjusting to maximum size of buffer
       
       /*
          here adjusting means 
          ex: count=513
              f_op=0 then 
              count = 512-0 = 512 bytes
       */
       
       /*copy to user */
       if(copy_to_user(buff,pcdev_data->buffer+(*f_pos),count))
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

       struct pcdev_private_data *pcdev_data = (struct pcdev_private_data*)filp->private_data;
      
      int max_size = pcdev_data->size;
    
        pr_info("write requested for %zu bytes \n",count);
        pr_info("Current file position before writting  %lld\n",*f_pos);
       
       /*Adjust the count */
        if((*f_pos+count)>max_size)
        	count = max_size - *f_pos;  //here we are adjusting to maximum size of buffer
       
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
       if(copy_from_user(pcdev_data->buffer+(*f_pos),buff,count))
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
        int ret;
        int minor_num;
        
        struct pcdev_private_data *pcdev_data;
        
        /*findount on which device file open was attempted bu the user space  */
        
        minor_num=MINOR(inode->i_rdev);
        pr_info("minor access = %d\n",minor_num);
        
        /*get devices private data structure */
        pcdev_data=container_of(inode->i_cdev,struct pcdev_private_data,cdev);
        
        /*to supply device private data to other methods of the driver */
        filp->private_data = pcdev_data;
        
        /*check permissions */
        ret = check_permission(pcdev_data->param,filp->f_mode);
        //here we are passing the device private data that is we only gave or registerd above and f_mode which is we are giving in userspace whenever file is opened.
        
        (!ret)?pr_info("open was successful\n"):pr_info("open was unsuccessful\n");
        
        return ret;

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


     int ret,i;

    /* 1.Dynamically allocate a device number */
   ret = alloc_chrdev_region(&pcdrv_data.device_number,0,NO_OF_DEVICES,"pcd_devices");
   if(ret<0)
   {
        pr_err("Alloc Char dev failed\n");   
        goto out;
   }
   
    /* 4. create device class under /sys/class/ */
   pcdrv_data.class_pcd=class_create(THIS_MODULE,"pcd_class");
   if(IS_ERR(pcdrv_data.class_pcd))   //here I am checking pointer is error or not 
   {
    	pr_err("class creation failed\n");
    	ret=PTR_ERR(pcdrv_data.class_pcd);  //here I am converting pointer to integer
    	goto unreg_chardev;
    	
   }
   
   //Loop strated here
   for(i=0;i<NO_OF_DEVICES;i++)
   {
   
   pr_info("%s : Device Number  <Major>:<minor> = %d:%d",__func__,MAJOR(pcdrv_data.device_number+i),MINOR(pcdrv_data.device_number+i));
   
   
 
   /*2.initiate the CDEV structure with fops */
   cdev_init(&pcdrv_data.pcdev_data[i].cdev,&pcd_fops);
   
   
   
   /*3.register a device (cdev) structure with VFS */
   pcdrv_data.pcdev_data[i].cdev.owner=THIS_MODULE;  //initiating owner member of CDEV structure 
   ret=cdev_add(&pcdrv_data.pcdev_data[i].cdev,pcdrv_data.device_number+i,1);
   if(ret<0)
   	goto cdev_del;
   	
   	
  /* 5.device file creation (orpopulate the sysfs class) populate the sysfs with device information */
   pcdrv_data.device_pcd = device_create(pcdrv_data.class_pcd,NULL,pcdrv_data.device_number+i,NULL,"pcd_%d",i);
   if(IS_ERR(pcdrv_data.device_pcd))   //here I am checking pointer is error or not 
   {
    	pr_err("Device creation failed\n");
    	ret=PTR_ERR(pcdrv_data.device_pcd);  //here I am converting pointer to integer
    	goto class_del;
    	
   }
 }
      
     pr_info("module init was successful\n");
     return 0;
     
class_del:
	//class_destroy(pcdrv_data.class_pcd);
	for(;i>=0;i--)
	{
	    device_destroy(pcdrv_data.class_pcd,pcdrv_data.device_number+i);
	    cdev_del(&pcdrv_data.pcdev_data[i].cdev);
	}
	class_destroy(pcdrv_data.class_pcd);	
	  
cdev_del:
	//cdev_del(&pcdrv_data.pcdev_data[i].cdev);
	
	 
unreg_chardev :
 	unregister_chrdev_region(pcdrv_data.device_number,NO_OF_DEVICES);
   
out: 
 	pr_info("module insertion failed\n");
 	return ret;
 	
 
}
static void __exit pcd_driver_cleanup(void)
{
     int i;
     for(i=0;i<NO_OF_DEVICES;i++)
	{
	    device_destroy(pcdrv_data.class_pcd,pcdrv_data.device_number+i);
	    cdev_del(&pcdrv_data.pcdev_data[i].cdev);
	}
	class_destroy(pcdrv_data.class_pcd);
    unregister_chrdev_region(pcdrv_data.device_number,NO_OF_DEVICES);
    pr_info("modules unloaded\n");

}
module_init(pcd_driver_init);
module_exit(pcd_driver_cleanup);

MODULE_LICENSE("GPL");  
MODULE_AUTHOR("SRIHARI");
MODULE_DESCRIPTION("A simple pseudo character driver handles 'n' devices");
MODULE_INFO(board,"BeagleBone Black Rev A5");

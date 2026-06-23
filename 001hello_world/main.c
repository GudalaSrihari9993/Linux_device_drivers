#include<linux/module.h>
static int __init helloworld_init(void)
{
    pr_info("hello world\n");
    return 0;
}
static void __exit helloworld_cleanup(void)
{
    pr_info("Good bye\n");
}

module_init(helloworld_init);
module_exit(helloworld_cleanup);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("SRIHARI");
MODULE_DESCRIPTION("A simple hello world kernel module");
MODULE_INFO(board,"BeagleBone Black Rev A5");
//hello this is my first driver 

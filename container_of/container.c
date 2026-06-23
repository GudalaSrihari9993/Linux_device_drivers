#include<stdio.h>
#include<stdlib.h>
struct some_data
{
     char a;
     int b;
     char c;
     int d;
};

struct some_data data;
void get_container(char *ptr)
{
    long offset;
    struct some_data temp;
    offset = (long)(&((struct some_data*)0)-> c);
    //offset = (int) ((char*)&temp.c - (char*)&temp.a);
     struct some_data *data1 = (struct some_data*)(ptr-offset);
     
     printf("address of container %p\n",data1);
     
     printf("a = %c\n",data1->a);
     printf("a = %d\n",data1->b);
     printf("a = %c\n",data1->c);
     printf("a = %d\n",data1->d);
}

int main()
{
     printf("address of container %p\n",&data);
     data.a = 'a';
     data.b = 10;
     data.c = 'c';
     data.d = 100;
     
     //passing member address to get container address
     get_container(&data.c);
}

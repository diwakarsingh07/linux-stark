#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
static int sample(unsigned long long *read_sectors,unsigned long long *written_sectors){
    FILE *file=fopen("/proc/diskstats","r");
    if(!file) return 0;
    char line[512], name[64], path[PATH_MAX];
    *read_sectors=*written_sectors=0;
    while(fgets(line,sizeof(line),file)){
        unsigned long long r,w;
        if(sscanf(line,"%*u %*u %63s %*u %*u %llu %*u %*u %*u %llu",name,&r,&w)!=3) continue;
        snprintf(path,sizeof(path),"/sys/block/%s/device",name);
        if(access(path,F_OK)==0){*read_sectors+=r;*written_sectors+=w;}
    }
    fclose(file);
    return 1;
}
int main(void){
    unsigned long long a,b,c,d;
    if(!sample(&a,&b)) return 1;
    sleep(1);
    if(!sample(&c,&d)||c<a||d<b) return 1;
    printf("Disk read %.1f / write %.1f KiB/s\n",(c-a)/2.0,(d-b)/2.0);
    return 0;
}

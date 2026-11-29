#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <glob.h>

static int cpu(unsigned long long *total, unsigned long long *idle) {
    FILE *f = fopen("/proc/stat","r");
    unsigned long long v[8];
    if (!f) return 0;
    int n = fscanf(f,"cpu %llu %llu %llu %llu %llu %llu %llu %llu",v,v+1,v+2,v+3,v+4,v+5,v+6,v+7);
    fclose(f);
    if(n != 8) return 0;
    *total=0;
    for(int i=0;i<8;i++) *total+=v[i];
    *idle=v[3]+v[4];
    return 1;
}
int main(void) {
    unsigned long long a,b,c,d;
    if(!cpu(&a,&b)) return 1;
    usleep(250000);
    if(!cpu(&c,&d)||c<=a) return 1;
    printf("CPU %.0f%%",100.0*(1.0-(double)(d-b)/(c-a)));
    FILE *f=fopen("/proc/meminfo","r");
    char line[512];
    long total=0,available=0;
    if(f){
        while(fgets(line,sizeof line,f)){
            sscanf(line,"MemTotal: %ld",&total);
            sscanf(line,"MemAvailable: %ld",&available);
        }
        fclose(f);
        if(total) printf(" | RAM %ld MiB",(total-available)/1024);
    }
    glob_t zones={0};
    if(!glob("/sys/class/thermal/thermal_zone*/temp",0,NULL,&zones)){
        long peak=-1,t;
        for(size_t i=0;i<zones.gl_pathc;i++){
            f=fopen(zones.gl_pathv[i],"r");
            if(f){if(fscanf(f,"%ld",&t)==1 && t>peak) peak=t; fclose(f);}
        }
        if(peak>=0) printf(" | THERMAL %ld°C",peak/1000);
    }
    globfree(&zones);
    int count=0;
    const char *tables[]={"/proc/net/tcp","/proc/net/tcp6"};
    for(int i=0;i<2;i++){
        f=fopen(tables[i],"r");
        if(f){while(fgets(line,sizeof line,f)){unsigned state;
            if(sscanf(line," %*u: %*s %*s %x",&state)==1 && state==1) count++;
        } fclose(f);}
    }
    printf(" | TCP %d\n",count);
    return 0;
}

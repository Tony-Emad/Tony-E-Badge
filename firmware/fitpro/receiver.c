// BG02 FitPro receiver. Host adapter uses memory staging only.
// Board integration must replace the staging buffer with storage callbacks.
#include <stdint.h>
typedef uint8_t u8;
typedef uint32_t u32;
enum {LIMIT=204800, CHUNK=5000, PART=520};
static u8 frame[CHUNK+14+PART], reply[40], staged[LIMIT];
static u32 used, expected, seq, status, kind, pending, rejCode, rejInfo, dbgCs, dbgWant, badChunks, retries;
static u32 be(const u8 *p,int n){u32 v=0;while(n--)v=v*256+*p++;return v;}
static u32 sum(const u8 *p,int n){u32 v=0;while(n--)v+=*p++;return v;}
#include "link.h"
u8 *input(void){return frame;}
u8 *output(void){return reply;}
u8 *media(void){return staged+4;}
u32 length(void){return status==2 && used>=4?used-4:0;}
u32 format(void){return kind;}
u32 receivedBytes(void){return used;}
u32 expectedBytes(void){return expected;}
u32 rejectCode(void){return rejCode;}
u32 rejectInfo(void){return rejInfo;}
u32 lastCs(void){return dbgCs;}
u32 lastWantCs(void){return dbgWant;}
u32 badChunkCount(void){return badChunks;}
static int response(u8 cmd,u32 value){
 int n=cmd==2?32:cmd==4?8:4;
 reply[0]=205;reply[1]=0;reply[2]=n+5;reply[3]=32;reply[4]=1;reply[5]=cmd;reply[6]=0;reply[7]=n;
 if(cmd==2){
 // Reference profile from sarthax/docs/BG02-STORAGE-READONLY.md (shortPkg=480 fits one BLE write)
 const u8 info[]={1,0,0,240,0,240,3,'K','6','6',5,'L','J','7','3','3',7,4,255,254,1,5,'J','Q','0','0','1',0,0,9,1,224};
 for(int i=0;i<n;i++)reply[8+i]=info[i];
 }else for(int i=n-1;i>=0;i--){reply[8+i]=value&255;value>>=8;}
 return 8+n;
}
static int ack(u32 v){status=v;if(v<1000)pending=0;return response(1,v);}
static int fail(u32 code,u32 info){rejCode=code;rejInfo=info;return ack(1);}
int receive(u32 size,u32 freeBytes,int charging){
 if(size==8 && frame[0]==0xdc)return 0;
 if(size==5 && frame[0]==205 && be(frame+1,2)==2 && frame[4]==1)return 0;
 if(size<8||size>CHUNK+14||frame[0]!=205||be(frame+1,2)!=size-3||frame[4]!=1||be(frame+6,2)!=size-8)return fail(1,size);
 u8 *p=frame+8,cmd=frame[5];u32 n=size-8;
 if(frame[3]==26&&!n)return identity(cmd);
 if(frame[3]==18||frame[3]==21)return settings(frame[3],cmd,p,n);
 if(frame[3]==32&&!n){
 if(cmd==3)return listDial();
 if(cmd==2||cmd==4||cmd==1)return response(cmd,cmd==4?freeBytes:status);
 }
 if(frame[3]!=31)return 0;
 if(cmd==2){
 if(charging)return ack(4);
 if(n!=17||be(p,4)!=5538||(p[4]!=1&&p[4]!=2)||p[5]!=8)return fail(2,(n<<16)|(p[4]<<8)|p[5]);
 expected=be(p+9,4);if(expected<16)return fail(3,expected);
 if(expected>LIMIT||expected>freeBytes)return ack(5);
 kind=p[4];used=seq=rejCode=rejInfo=badChunks=retries=0;pending=1;return ack(1000);
 }
 if(!pending)return fail(4,cmd);
 if(cmd==1){
 if(n<=6)return fail(5,n);
 u32 s=be(p,2),cs=sum(p,n-4),wantCs=be(p+n-4,4);
 dbgCs=cs;dbgWant=wantCs;
 if(cs!=wantCs){
  rejCode=7;rejInfo=(s<<16)|((cs^wantCs)&0xffff);badChunks++;
  if(++retries>8)return fail(7,rejInfo);
  return ack(1000+seq);
 }
 if(s==seq&&seq>0)return ack(1000+seq);
 if(s!=seq+1){
  rejCode=6;rejInfo=(seq<<16)|s;badChunks++;
  if(++retries>8)return fail(6,rejInfo);
  return ack(1000+seq);
 }
 if(n-6>expected-used)return fail(8,n-6);
 retries=0;
 for(u32 i=2;i<n-4;i++)staged[used++]=p[i];
 return ack(1000+ ++seq);
 }
 if(cmd!=3||n!=4||used!=expected)return fail(9,(cmd<<24)|(used&0xffffff));
 dbgCs=sum(staged,used);dbgWant=be(p,4);
 if(be(staged,4)!=used-4||dbgCs!=dbgWant)return fail(10,be(staged,4));
 if(kind==2?(be(staged+4,2)!=0xffd8||be(staged+used-2,2)!=0xffd9):(be(staged+4,4)!=0x52494646||be(staged+12,4)!=0x41564920))return fail(11,be(staged+4,4));
 return ack(2);
}

// Logical FitPro frames can span writes or arrive back-to-back in one write.
static u32 buffered;
static u8 part[PART];
u8 *fragment(void){return part;}
u32 remaining(void){return buffered;}
void disconnect(void){buffered=pending=used=expected=seq=status=finding=retries=0;}
int ingest(u32 n,u32 available,int charging){
    if(n>sizeof part||buffered+n>sizeof frame){disconnect();return -1;}
    for(u32 i=0;i<n;i++)frame[buffered++]=part[i];
    if(buffered<3)return 0;
    if(frame[0]!=205&&frame[0]!=0xdc){disconnect();return -1;}
    u32 want=be(frame+1,2)+3;
    if(want>CHUNK+14||want<5){disconnect();return -1;}
    if(buffered<want)return 0;
    int out=receive(want,available,charging);
    u32 left=buffered-want;
    for(u32 i=0;i<left;i++)frame[i]=frame[want+i];
    buffered=left;
    return out;
}

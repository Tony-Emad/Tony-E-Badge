// Commands seen on the user's BG02 and SuperBand 2.1.28.
// The simulator uses a locally administered identity, never the badge address.
static u8 address[6]={0x02,0,0,0,0,1};
static u32 clockWord, activeSize=24576;
static int finding;
void setSize(u32 size){activeSize=size;}
u32 clockValue(void){return clockWord;}
int findActive(void){return finding;}

static int notification(u8 module,u8 key,const u8 *data,int count){
    reply[0]=0xcd; reply[1]=0; reply[2]=5+count;
    reply[3]=module; reply[4]=1; reply[5]=key;
    reply[6]=0; reply[7]=count;
    for(int i=0;i<count;i++)reply[8+i]=data[i];
    return count+8;
}

static int settings(u8 mod,u8 key,const u8 *data,u32 count){
    if(mod==0x12 && key==1 && count==4) clockWord=be(data,4);
    else if(mod==0x12 && key==11 && count==1) finding=data[0]!=0;
    else if(mod==0x12 && count==1 && (key==10||key==0xff||key==21)) {}
    else if(mod==0x15 && key==6 && count==1) {}
    else return 0;
    reply[0]=0xdc;reply[1]=0;reply[2]=5;reply[3]=mod;reply[4]=key;
    reply[5]=0;reply[6]=8+count;reply[7]=1;
    return 8;
}
static int identity(u8 cmd){
    static const u8 features[]={1,32,0,0,0,1};
    static const u8 name[]={4,'B','G','0','2'};
    switch(cmd){
      case 28:return notification(26,cmd,features,6);
      case 10:return notification(26,cmd,address,6);
      case 12:return notification(26,cmd,name,5);
      default:return 0;
    }
}
static int listDial(void){
    const u8 data[]={1,8,0,0,0x15,0xa2,15,activeSize>>16,activeSize>>8,activeSize};
    return notification(32,3,data,10);
}

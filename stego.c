#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include "stego.h"

//                 =========MAIN========

int main(int argc,char *argv[])
{
    if(argc < 3)
    {
        gethelp(argv[0]);
        return 1;
    }
    operation mode = getmode(argv[1]);
    Status status = STATUS_SUCCESS;  //lets assume its valid

    switch(mode)
    {
        case MODE_ENCODE:
            if(argc == 4)
               status = encode(argv[2],argv[3]);
            else
               status = STATUS_INVALID_ARGS;
            break;
        case MODE_DECODE:
            if(argc == 3)
               status = decode(argv[2]);
            else
               status = STATUS_INVALID_ARGS;
            break;
        default:
             status = STATUS_INVALID_ARGS;
             break;
    }

    if(status != STATUS_SUCCESS)
        printStatus(status);

}

//=========GET HELP==========
//This is called if u enter invalid args
void gethelp(const char *argv)
{
    printf("Usage:\n%s -e <image.bmp> <secret.txt>\n%s -d <stego.bmp>\n",argv,argv);

}

//To overwrite the LSB bits of bmp file
unsigned char setLSB(unsigned char byte,int bit)
{
    return (byte & 0xFE) | (bit&1);  //clears the LSB and bit&1 tells whether the bit u encode is 1 or 0
}

//to get the LSB bits of encoded bmp file
int getLSB(unsigned char byte)
{
    return byte&1;
}

//                         ========writing bits into LSB=============

void writebits(unsigned char *image,int *offset,unsigned char *data,int bitcount)
{
    //we are recieving (image) and in that we encode data and increment offset, (*data) is data to be encoded ,and bitcount is bit size
    for(int i=0;i<bitcount;i++)  //iterate through every bit
    {
        int bit = (data[i/8] >> (7-(i%8)))&1;
        image[*offset]=setLSB(image[*offset],bit);
        (*offset)++;

    }
}

//                         ==========Reading bits of LSB=============

void readbits(unsigned char *image,int *offset,unsigned char *buffer,int bitcount)
{
    memset(buffer,0,(bitcount+7)/8);
    for(int i=0;i<bitcount;i++)
    {
        int bit = getLSB(image[*offset]);
        buffer[i/8] |= (bit<<(7-(i%8)));
        (*offset)++;
    }
}

operation getmode(char *arg)
{
    if(strcmp(arg,"-e")==0)
       return MODE_ENCODE;
    if(strcmp(arg,"-d")==0)
       return MODE_DECODE;
    return MODE_INVALID;
}

void printStatus(Status status)
{
    switch(status)
    {
        case STATUS_FILE_ERROR:
              printf("ERROR: COULD NOT OPEN FILE\n");
              break;
        case STATUS_NO_HIDDENDATA:
              printf("NO HIDDEN DATA\n");
              break;
        case STATUS_INVALID_ARGS:
              printf("INVALID ARGS PROVIDED\n");
              break;
        default:
              break;
    }
}


//                        ========ENCODE========
Status encode(char *bmpfile,char *secretfile)
{

    FILE *fimg = fopen(bmpfile,"rb");
    FILE *fsecret = fopen(secretfile,"rb");

    if(!fimg || !fsecret)
       return STATUS_FILE_ERROR;
    
    //finding the length of text
    fseek(fsecret,0,SEEK_END);
    int msglen = ftell(fsecret);
    rewind(fsecret);

    if(msglen<=0)
    {
        fclose(fimg);
        fclose(fsecret);
        return STATUS_INVALID_ARGS;

    }

    //assigning a pointer for that data to store
    char *msgdata = malloc(msglen);
    if(!msgdata)
    {
        fclose(fimg);
        fclose(fsecret);
        return STATUS_FILE_ERROR;
    }
    fread(msgdata,1,msglen,fsecret);  //reading every byte of data from fsecret into msgdata
    fclose(fsecret);  //No further operations with fsecret better to close

    //get extension of file
    char *str=secretfile;
    char *dotpos=NULL;
    int len1=strlen(secretfile);      //reading size of filename
    for(int i=0;str[i]!='\0';i++)
    {
        if(str[i]=='.')
        {
            dotpos=&str[i];  //stores the address of dot and terminate
            break;
        }
    }
    if(dotpos==NULL)
    {
        printf("Extension is not found\n"); //if dot is not found
        free(msgdata);
        return STATUS_INVALID_ARGS;
    }

    int extlen=strlen(dotpos);

    //reading the length of bmp image
    fseek(fimg,0,SEEK_END);
    int imgsize = ftell(fimg);
    rewind(fimg);

    unsigned char *imgdata = malloc(imgsize);
    if(!imgdata)
    {
        fclose(fimg);
        fclose(fsecret);
        return STATUS_INVALID_ARGS;
    }
    fread(imgdata,1,imgsize,fimg); //we are having the data of bmp file in fimg and loading it to imgdata
    fclose(fimg);

    int offset = HEADER_SIZE;
    
    //write key
    writebits(imgdata,&offset,(unsigned char*)KEY,strlen(KEY)*8);

    //size of extension 
    writebits(imgdata,&offset,(unsigned char*)&extlen,32);   //32 because length is just an integer value

    //extension string
    writebits(imgdata,&offset,(unsigned char*)dotpos,extlen*8);

    //secret text size
    writebits(imgdata,&offset,(unsigned char*)&msglen,32);

    //secret text
    writebits(imgdata,&offset,(unsigned char*)msgdata,msglen*8);

    //save into file
    FILE *out=fopen("stegeo2.bmp","wb");
    if(!out)
    {
        printf("ERROR: Could not open file\n");
        free(imgdata);
        free(msgdata);
        return STATUS_FILE_ERROR;
    }
    size_t written = fwrite(imgdata,1,imgsize,out);
    if(written != imgsize)
    {
        printf("ERROR: Could not write full BMP file\n");
        fclose(out);
        free(imgdata);
        free(msgdata);
        return STATUS_FILE_ERROR;
    }

    fclose(out);
    printf("Encoding done-->stegeo2.bmp is created\n");
    free(imgdata);
    free(msgdata);
    return STATUS_SUCCESS;
}

//                      =======DECODE=======

Status decode(char *stegeo2bmp)
{
    FILE *fimg=fopen(stegeo2bmp,"rb");
    if(!fimg)
    {
        return STATUS_FILE_ERROR;
    }
    fseek(fimg,0,SEEK_END);
    int imgsize = ftell(fimg);
    rewind(fimg);

    unsigned char *imgdata = malloc(imgsize);
    fread(imgdata,1,imgsize,fimg);
    fclose(fimg);

    int offset = HEADER_SIZE;

    //decode key
    unsigned char keybuf[3]={0};
    readbits(imgdata,&offset,keybuf,strlen(KEY)*8);
    if(strcmp((char*)keybuf,KEY)!=0)
    {
        free(imgdata);
        return STATUS_NO_HIDDENDATA;
    }

    //decode length
    int extlen;
    readbits(imgdata,&offset,(unsigned char*)&extlen,32);

    //decode string
    char *ext = malloc(extlen+1);
    readbits(imgdata,&offset,(unsigned char*)ext,extlen*8);
    ext[extlen]='\0';

    //decode message length
    int msglen;
    readbits(imgdata,&offset,(unsigned char*)&msglen,32);

    //decode msgdata
    char *msgdata = malloc(msglen);
    readbits(imgdata,&offset,(unsigned char*)msgdata,msglen*8);
    msgdata[msglen]='\0';

    //save output file
    char outfile[1024];
    sprintf(outfile,"decoded%s",ext);
    FILE *out = fopen(outfile,"wb");
    fwrite(msgdata,1,msglen,out);
    fclose(out);
    
    printf("Decoding done-->%s created\n",outfile);

    free(imgdata);
    free(ext);
    free(msgdata);
    return STATUS_SUCCESS;


}
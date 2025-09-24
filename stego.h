#define HEADER_SIZE 54
#define KEY "#*"

//===============ENUMS================
typedef enum
{
    MODE_ENCODE,
    MODE_DECODE,
    MODE_INVALID,
} operation;

typedef enum
{
    STATUS_SUCCESS,
    STATUS_FILE_ERROR,
    STATUS_NO_HIDDENDATA,
    STATUS_INVALID_ARGS,
} Status;


//========= FUNCTION PROTOTYPES =========
void gethelp(const char *argv);

unsigned char setLSB(unsigned char byte, int bit);
int getLSB(unsigned char byte);

void writebits(unsigned char *image, int *offset, unsigned char *data, int bitcount);
void readbits(unsigned char *image, int *offset, unsigned char *buffer, int bitcount);

operation getmode(char *arg);
void printStatus(Status status);

Status encode(char *bmpfile, char *secretfile);
Status decode(char *stegeo2bmp);
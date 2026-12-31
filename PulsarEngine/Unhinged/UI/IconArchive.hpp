#ifndef _UNHINGED_ICONARCHIVE_
#define _UNHINGED_ICONARCHIVE_

//Takes single files out of a compressed (Yaz0) U8 archive without unpacking all of it: only the last 4 KB
//of what comes out are kept, which is as far back as the compression can look. No game code, so it can be
//tried on a computer too
namespace Unhinged {

struct Yaz0Stream {
    static const unsigned int WINDOW = 0x1000;
    const unsigned char* src;
    const unsigned char* end;
    unsigned int position; //bytes given out so far
    unsigned int code;
    int codeBits;
    unsigned int copyLeft;
    unsigned int copyFrom;
    unsigned char window[WINDOW];
    //Brings the next part of the file in, moving src and end. Null if the whole file is already there
    void (*refill)(Yaz0Stream& stream, void* user);
    void* user;

    void Start(const unsigned char* file, unsigned int size) {
        src = file + 16;
        end = file + size;
        position = 0;
        code = 0;
        codeBits = 0;
        copyLeft = 0;
        copyFrom = 0;
        refill = 0;
        user = 0;
    }

    unsigned char In() {
        if(src >= end && refill != 0) refill(*this, user);
        return src < end ? *src++ : 0;
    }

    unsigned char Next() {
        unsigned char byte;
        if(copyLeft == 0) {
            if(codeBits == 0) {
                code = this->In();
                codeBits = 8;
            }
            const bool isPlain = (code & 0x80) != 0;
            code <<= 1;
            --codeBits;
            if(!isPlain) {
                const unsigned int first = this->In();
                const unsigned int back = ((first & 0xF) << 8 | this->In()) + 1;
                copyLeft = (first >> 4) == 0 ? this->In() + 0x12 : (first >> 4) + 2;
                copyFrom = position - back;
            }
        }
        if(copyLeft != 0) {
            byte = window[copyFrom++ % WINDOW];
            --copyLeft;
        }
        else byte = this->In();
        window[position++ % WINDOW] = byte;
        return byte;
    }

    void Read(unsigned char* dest, unsigned int size) { for(unsigned int i = 0; i < size; ++i) dest[i] = this->Next(); }
};

inline unsigned int BigEndian(const unsigned char* at) {
    return static_cast<unsigned int>(at[0]) << 24 | at[1] << 16 | at[2] << 8 | at[3];
}

//The table of a U8 archive: its header, one entry of 12 bytes for every file and folder, then their names
struct U8Table {
    const unsigned char* data; //the archive from its start up to the data of the first file

    //False if there is no file of that name
    bool Find(const char* name, unsigned int& offset, unsigned int& size) const {
        const unsigned char* nodes = data + BigEndian(data + 4);
        const unsigned int count = BigEndian(nodes + 8);
        const char* names = reinterpret_cast<const char*>(nodes + count * 12);
        for(unsigned int n = 1; n < count; ++n) {
            const unsigned char* node = nodes + n * 12;
            if(node[0] != 0) continue; //a folder
            const char* other = names + (BigEndian(node) & 0xFFFFFF);
            const char* wanted = name;
            while(*wanted != '\0' && *wanted == *other) { ++wanted; ++other; }
            if(*wanted != *other) continue;
            offset = BigEndian(node + 4);
            size = BigEndian(node + 8);
            return true;
        }
        return false;
    }
};

}//namespace Unhinged
#endif

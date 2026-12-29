#include <kamek.hpp>

//Test builds only (build.ps1 -LocalServer): every online address of the game becomes this computer, where a
//WiiLink WFC server is run by hand. Nothing is downloaded from it and no HTTPS is used. PAL only

#ifdef UGP_LOCAL_SERVER
namespace Unhinged {
namespace Online {

struct Host { u32 address; const char* text; };
static const Host hosts[] = {
    { 0x802757A0, "127.0.0.1" },
    { 0x802757B4, "127.0.0.1" },
    { 0x80276530, "127.0.0.1" },
    { 0x8027654C, "127.0.0.1" },
    { 0x80276568, "127.0.0.1" },
    { 0x80276588, "127.0.0.1" },
    { 0x802765A8, "127.0.0.1" },
    { 0x802765CC, "127.0.0.1" },
    { 0x802765EC, "127.0.0.1" },
    { 0x8027660C, "127.0.0.1" },
    { 0x8027662C, "127.0.0.1" },
    { 0x8027664C, "127.0.0.1" },
    { 0x80276670, "127.0.0.1" },
    { 0x80276694, "127.0.0.1" },
    { 0x80279D58, "http://127.0.0.1/SakeStorageServer/StorageServer.asmx" },
    { 0x80279DA4, "http://127.0.0.1/SakeFileServer/upload.aspx" },
    { 0x80279DE4, "http://127.0.0.1/SakeFileServer/download.aspx" },
    { 0x8027A400, "http://127.0.0.1/ac" },
    { 0x8027A428, "http://127.0.0.1/ac" },
    { 0x8027A44C, "http://127.0.0.1/ac" },
    { 0x8027A480, "http://127.0.0.1/pr" },
    { 0x8027A4A8, "http://127.0.0.1/pr" },
    { 0x8027A4CC, "http://127.0.0.1/pr" },
    { 0x8027AD58, "127.0.0.1" },
    { 0x8027B4D0, "127.0.0.1" },
    { 0x8027BEE8, "127.0.0.1" },
    { 0x8027D084, "127.0.0.1" },
    { 0x8027DA78, "127.0.0.1" },
    { 0x8027DCA0, "127.0.0.1" },
    { 0x8027DCBC, "127.0.0.1" },
    { 0x8027DCD8, "127.0.0.1" },
    { 0x8027DE28, "127.0.0.1" },
    { 0x8027DEB4, "127.0.0.1" },
    { 0x8027E0A0, "http://127.0.0.1/SakeStorageServer/StorageServer.asmx" },
};

static int UseThisComputer() {
    if(*reinterpret_cast<const char*>(0x80000003) != 'P') return 0;
    for(u32 i = 0; i < sizeof(hosts) / sizeof(hosts[0]); ++i) {
        char* to = reinterpret_cast<char*>(hosts[i].address);
        const char* from = hosts[i].text;
        do *to++ = *from; while(*from++ != '\0');
    }
    return 0;
}
kmOnLoad(UseThisComputer);

kmWrite32(0x8011540C, 0x38000000); //plain HTTP
kmWrite32(0x800EE3A0, 0x2C030000); //as WiiLink does
kmWrite32(0x800ECAAC, 0x7C7E1B78);

}//namespace Online
}//namespace Unhinged
#endif

/* Join a friend's room straight from boot.
 *
 * A launcher leaves a request in join.bin, next to the mod's Settings.pul: which license to open and the friend code
 * of the host, who must already be on that license's friend roster. The host needs either Open Host (the + button,
 * given by the server's payload) or to have added the player back. The request is used once. The game boots into
 * the online mode with that license, opens the friend menu and does what "Join Friend" does.
 * Same rules as the one made for HNS Plus, modeled on Retro Rewind's Extra/DiscordInvite.cpp.
 *
 * Record, big endian, 64 bytes: magic "UGJ1", license 1-4, friend code (high word, low word),
 * FNV-1a of those 16 bytes, padding. PAL only
 */
#include <kamek.hpp>
#include <MarioKartWii/RKNet/RKNetController.hpp>
#include <MarioKartWii/UI/Section/SectionMgr.hpp>
#include <MarioKartWii/UI/Page/Other/FriendRoom.hpp>
#include <IO/IO.hpp>
#include <PulsarSystem.hpp>
#include <Unhinged/Online/FriendJoin.hpp>
#include <Settings/UI/ExpWFCMainPage.hpp>

namespace Unhinged {
namespace Online {

struct JoinRequest {
    u32 magic, license, codeHigh, codeLow, checksum;
    u32 padding[11];
};
size_assert(JoinRequest, 0x40);

static u32 joinCode[2]; //both 0 when there is nothing to join
static u16 joinFrames;
static bool friendsOpened;

static bool IsPending() { return (joinCode[0] | joinCode[1]) != 0; }
static void Cancel() { joinCode[0] = joinCode[1] = 0; }

u8 TakeJoinRequest() {
    if(*reinterpret_cast<const char*>(0x80000003) != 'P') return 0; //the addresses below are those of the PAL game

    char path[IOS::ipcMaxPath];
    snprintf(path, IOS::ipcMaxPath, "%s/%s", Pulsar::System::sInstance->GetModFolder(), "join.bin");
    Pulsar::IO* io = Pulsar::IO::sInstance;
    if(!io->OpenFile(path, Pulsar::FILE_MODE_READ_WRITE)) return 0;

    alignas(0x20) JoinRequest request;
    const bool isRead = io->Read(sizeof(JoinRequest), &request) == sizeof(JoinRequest);
    u32 hash = 2166136261u;
    for(int i = 0; i < 16; ++i) hash = (hash ^ reinterpret_cast<const u8*>(&request)[i]) * 16777619u;

    u8 license = 0;
    if(isRead && request.magic == 'UGJ1' && request.checksum == hash && request.license >= 1 && request.license <= 4) {
        license = request.license;
        joinCode[0] = request.codeHigh;
        joinCode[1] = request.codeLow;
        //Spend it first: a request that cannot be cleared would come back forever
        request.magic = 0;
        if(io->Overwrite(sizeof(JoinRequest), &request) != sizeof(JoinRequest)) {
            Cancel();
            license = 0;
        }
    }
    io->Close();
    return license;
}

//Friend menu, each frame
static void FriendsMenuUpdate(Pages::WFCFriendsMenu* page) {
    if(!IsPending() || page->currentState != STATE_ACTIVE || page->updateState) return;
    const RKNet::Controller* controller = RKNet::Controller::sInstance;
    Section* section = SectionMgr::sInstance->curSection;
    //Wait until the connection is idle, as the roster's own button requires
    if(controller == nullptr || controller->connectionState != RKNet::CONNECTIONSTATE_IDLE || section == nullptr) return;

    typedef int (*GetFriendIdx)(FriendList*, const u32*);
    typedef int (*GetFriendStatus)(FriendList*, u32);
    typedef u8 (*IsBusy)(FriendList*);
    typedef void (*FriendListFunc)(FriendList*);

    FriendList* list = section->friendList;
    Pages::FriendRoomWaiting* waiting = section->Get<Pages::FriendRoomWaiting>();
    //Half a minute covers the friend data download; then leave the menu alone
    if(list == nullptr || waiting == nullptr || joinFrames > 60 * 30) {
        Cancel();
        return;
    }
    const int index = reinterpret_cast<GetFriendIdx>(0x805d2778)(list, joinCode);
    if(index < 0 || index >= 30) {
        Cancel();
        return;
    }
    const u8 busy = reinterpret_cast<IsBusy>(0x805d294c)(list);
    if(!busy && reinterpret_cast<GetFriendStatus>(0x805d28c8)(list, index) == 3) { //hosting a room
        Cancel();
        u32* choice = reinterpret_cast<u32*>(waiting->unknown_0x350);
        choice[0] = 1;
        choice[1] = index;
        page->nextPage = PAGE_FRIEND_ROOM_WAITING;
        page->EndStateAnimated(0, 0.0f);
        return;
    }
    if(joinFrames++ % 60 == 0) {
        //A friend added by code shows as hosting only after its data arrives
        if(!busy) reinterpret_cast<FriendListFunc>(0x805d29dc)(list);
        reinterpret_cast<FriendListFunc>(0x805d2a50)(list);
    }
}
kmWritePointer(0x808bfe98, FriendsMenuUpdate); //WFCFriendsMenu vtable, AfterControlUpdate (empty in the game)

}//namespace Online
}//namespace Unhinged

//Online main menu, each frame: presses "Friends" once while a request waits.
//The hooks of this file must end with a normal return, not a jump: WiiCompiled would not find them
void Pulsar::UI::ExpWFCMain::AfterControlUpdate() {
    using namespace Unhinged::Online;
    if(!IsPending() || this->currentState != STATE_ACTIVE || this->updateState) return;
    if(friendsOpened) { //back from the friend menu: the player gave up
        Cancel();
        return;
    }
    friendsOpened = true;
    typedef void (*OnFriendsClick)(Pages::WFCMainMenu*, PushButton*, u32);
    reinterpret_cast<OnFriendsClick>(0x8064bea0)(this, &this->friendsButton, 0);
}

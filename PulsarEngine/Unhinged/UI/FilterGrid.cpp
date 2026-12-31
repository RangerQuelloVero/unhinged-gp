#include <kamek.hpp>
#include <core/rvl/DVD/dvd.hpp>
#include <core/RK/RKSceneManager.hpp>
#include <MarioKartWii/Scene/RootScene.hpp>
#include <core/rvl/os/OS.hpp>
#include <core/rvl/os/OSCache.hpp>
#include <core/RK/RKSystem.hpp>
#include <core/nw4r/ut/Misc.hpp>
#include <MarioKartWii/System/Identifiers.hpp>
#include <PulsarSystem.hpp>
#include <Settings/UI/SettingsPanel.hpp>
#include <Unhinged/Rules.hpp>
#include <Unhinged/UI/FilterGrid.hpp>
#include <Unhinged/UI/IconArchive.hpp>

namespace Pulsar {
namespace UI {

//Buttons in the order of the settings pages of the items, then of the events, see tools/make_pack.py.
//Items of the game take their icon from the disc, ours and the events are in Pulsar's UI assets
static const char* const ICONS[FilterGrid::BUTTONS] = {
    "tt_item_kame_green.tpl", "tt_item_kame_green_3.tpl", "tt_item_kame_red.tpl", "tt_item_kame_red_3.tpl",
    "tt_item_banana.tpl", "item_banana_3.tpl", "tt_item_dummybox.tpl", "tt_item_kinoko.tpl",
    "tt_item_kinoko_3.tpl", "tt_item_star.tpl", "tt_item_GoldenKinoko.tpl", "fm_item_kinoko_l.tpl",
    "tt_item_bomb_hei.tpl", "tt_item_kame_wing.tpl", "tt_item_thunder.tpl", "fm_item_gesso.tpl",
    "fm_item_pow.tpl", "fm_item_pikakumo.tpl", "tt_item_killer.tpl",
    "ug_orb.tpl", "ug_bubb.tpl", "ug_boo.tpl",
    "ug_fog.tpl", "ug_ice.tpl", "ug_torn.tpl", "ug_comet.tpl", "ug_fren.tpl", "ug_rain.tpl",
};
static const int DISC_ICONS = 19;
static const int ITEM_ROWS[3] = { 8, 8, 6 };
static const float ITEM_ROW_Y[3] = { 90.0f, 30.0f, -30.0f };
static const float EVENT_ROW_Y = 20.0f;
static const float SPACING = 72.0f;
static const u32 ALIGN = 0x20;
static const u32 CHUNK = 0x8000; //of the archive read from the disc at a time
static const u32 ROOM_NEEDED = 0x48000; //the chunk, the table and the textures

struct DiscFile {
    DVD::FileInfo info;
    u32 read;
    u8* chunk;
};

static void ReadChunk(Unhinged::Yaz0Stream& stream, void* user) {
    DiscFile& file = *static_cast<DiscFile*>(user);
    const u32 left = file.info.length - file.read;
    if(left == 0) return;
    const u32 size = left < CHUNK ? left : CHUNK;
    DVD::ReadPrio(&file.info, file.chunk, nw4r::ut::RoundUp(size, ALIGN), file.read, 2);
    file.read += size;
    stream.src = file.chunk;
    stream.end = file.chunk + size;
}

//The menu leaves little room in its own memory, how little depends on where it was opened from
static EGG::Heap* FindRoom() {
    EGG::Heap* heaps[4];
    heaps[0] = RKSystem::mInstance.sceneManager->currentScene->mainMEMHeap;
    heaps[1] = RKSystem::mInstance.sceneManager->currentScene->otherMEMHeap;
    heaps[2] = RootScene::sInstance->expHeapGroup.heaps[1];
    heaps[3] = RKSystem::mInstance.EGGSystem;
    for(int i = 0; i < 4; ++i) {
        const u32 free = heaps[i]->getAllocatableSize(ALIGN);
        OS::Report("UGP icons: heap %d has %d bytes\n", i, free);
        if(free >= ROOM_NEEDED) return heaps[i];
    }
    return nullptr;
}

//Copies the textures of the items out of the race archive on the disc, reading it a piece at a time.
//The heap must have been unlocked
static void LoadDiscIcons(EGG::Heap* heap, void** out) {
    DiscFile* file = static_cast<DiscFile*>(EGG::Heap::alloc(sizeof(DiscFile), ALIGN, heap));
    Unhinged::Yaz0Stream* stream = static_cast<Unhinged::Yaz0Stream*>(EGG::Heap::alloc(sizeof(Unhinged::Yaz0Stream), ALIGN, heap));
    u8* chunk = static_cast<u8*>(EGG::Heap::alloc(CHUNK, ALIGN, heap));
    int found = 0;
    if(file != nullptr && stream != nullptr && chunk != nullptr && DVD::Open("Scene/UI/Race.szs", &file->info)) {
        file->chunk = chunk;
        file->read = 0;
        stream->Start(chunk, 0);
        stream->refill = &ReadChunk;
        stream->user = file;
        ReadChunk(*stream, file);
        stream->src = chunk + 16; //past the header of the compressed file

        u8 header[16];
        stream->Read(header, sizeof(header));
        const u32 tableSize = Unhinged::BigEndian(header + 12); //where the data of the files starts
        u8* table = nullptr;
        if(tableSize > sizeof(header) && tableSize < 0x10000) table = static_cast<u8*>(EGG::Heap::alloc(tableSize, ALIGN, heap));
        if(table != nullptr) {
            memcpy(table, header, sizeof(header));
            stream->Read(table + sizeof(header), tableSize - sizeof(header));

            Unhinged::U8Table archive;
            archive.data = table;
            u32 offsets[DISC_ICONS];
            u32 sizes[DISC_ICONS];
            for(int i = 0; i < DISC_ICONS; ++i) {
                if(!archive.Find(ICONS[i], offsets[i], sizes[i])) offsets[i] = 0;
            }
            //The archive comes out from start to end: take the textures in the order they are in
            for(;;) {
                int next = -1;
                for(int i = 0; i < DISC_ICONS; ++i) {
                    if(out[i] != nullptr || offsets[i] < stream->position) continue;
                    if(next < 0 || offsets[i] < offsets[next]) next = i;
                }
                if(next < 0) break;
                u8* texture = static_cast<u8*>(EGG::Heap::alloc(sizes[next], ALIGN, heap));
                if(texture == nullptr) break;
                while(stream->position < offsets[next]) stream->Next();
                stream->Read(texture, sizes[next]);
                OS::DCStoreRange(texture, sizes[next]);
                out[next] = texture;
                ++found;
            }
            EGG::Heap::free(table, heap);
        }
        DVD::Close(&file->info);
    }
    if(chunk != nullptr) EGG::Heap::free(chunk, heap);
    if(stream != nullptr) EGG::Heap::free(stream, heap);
    if(file != nullptr) EGG::Heap::free(file, heap);
    OS::Report("UGP icons: %d of %d\n", found, DISC_ICONS);
}

//Whether the preset of the filters leaves the button on, and the choice it has on its own page
static SettingsPanel& Panel() {
    return *ExpSection::GetSection()->GetPulPage<SettingsPanel>();
}

FilterGrid::FilterGrid() : hasIcons(false), showsEvents(false), texturesHeap(nullptr) {
    externControlCount = 3; //save and the arrows, as on the settings pages
    for(int i = 0; i < BUTTONS; ++i) this->textures[i] = nullptr;
    internControlCount = BUTTONS;
    extraControlNumber = 0;
    hasBackButton = true;
    controlSources = 2;
    titleBmg = BMG_FILTER_GRID;
    nextPageId = PAGE_NONE;
    prevPageId = static_cast<PageId>(PULPAGE_SETTINGS);
    nextSection = SECTION_NONE;
    movieStartFrame = -1;
    isLocked = false;
    controlCount = 0;
    activePlayerBitfield = 1;

    onToggleHandler.subject = this;
    onToggleHandler.ptmf = &FilterGrid::OnToggle;
    onSelectHandler.subject = this;
    onSelectHandler.ptmf = &FilterGrid::OnSelect;
    onDeselectHandler.subject = this;
    onDeselectHandler.ptmf = &FilterGrid::OnDeselect;
    onArrowHandler.subject = this;
    onArrowHandler.ptmf = &FilterGrid::OnArrow;
    onBackPressHandler.subject = this;
    onBackPressHandler.ptmf = &FilterGrid::OnBack;

    this->controlsManipulatorManager.Init(1, false);
    this->SetManipulatorManager(controlsManipulatorManager);
    this->controlsManipulatorManager.SetGlobalHandler(BACK_PRESS, onBackPressHandler, false, false);
}

void FilterGrid::OnInit() {
    MenuInteractable::OnInit();
    this->SetTransitionSound(0, 0);
}

//Only when the grid of the items is first opened
void FilterGrid::LoadIcons() {
    if(this->hasIcons || this->showsEvents) return;
    this->hasIcons = true;

    EGG::Heap* heap = FindRoom();
    if(heap == nullptr) return;
    //The menu is already running, so its memory is locked: allocating would stop the game
    const u16 lock = heap->SetDameFlag(0);
    LoadDiscIcons(heap, this->textures);
    heap->SetDameFlag(lock);
    this->texturesHeap = heap;

    for(int i = 0; i < DISC_ICONS; ++i) {
        if(this->textures[i] == nullptr) continue;
        this->buttons[i].layout.GetPaneByName("color_yajirushi")->GetMaterial()->GetTexMapAry()->ReplaceImage(static_cast<TPLPalettePtr>(this->textures[i]));
    }
}

FilterGrid::~FilterGrid() {
    for(int i = 0; i < DISC_ICONS; ++i) {
        if(this->textures[i] != nullptr) EGG::Heap::free(this->textures[i], this->texturesHeap);
    }
}

UIControl* FilterGrid::CreateControl(u32 id) {
    if(id >= BUTTONS) return nullptr;
    PushButton& button = this->buttons[id];
    this->AddControl(this->controlCount++, button, 0);
    button.Load(UI::buttonFolder, "ItemArrow", "Arrow0", 1, 0, false);
    button.buttonId = id;

    button.SetOnClickHandler(this->onToggleHandler, 0);
    button.SetOnSelectHandler(this->onSelectHandler);
    button.SetOnDeselectHandler(this->onDeselectHandler);

    //Each of the two pages has its own icons: items in rows, events in one
    int row = 0;
    int column = id;
    float y = EVENT_ROW_Y;
    int inRow = EVENT_BUTTONS;
    if(id < ITEM_BUTTONS) {
        while(column >= ITEM_ROWS[row]) column -= ITEM_ROWS[row++];
        y = ITEM_ROW_Y[row];
        inRow = ITEM_ROWS[row];
    }
    else column -= ITEM_BUTTONS;
    //The position is the sum of the second and third, the size their product: the one from the layout file goes
    button.positionAndscale[1].position.x = SPACING * (static_cast<float>(column) - 0.5f * static_cast<float>(inRow - 1));
    button.positionAndscale[1].position.y = y;
    button.positionAndscale[2].position.x = 0.0f;
    button.positionAndscale[2].position.y = 0.0f;
    for(int i = 1; i < 3; ++i) {
        button.positionAndscale[i].scale.x = 1.0f;
        button.positionAndscale[i].scale.z = 1.0f;
    }
    return &button;
}

UIControl* FilterGrid::CreateExternalControl(u32 id) {
    PushButton* button = new(PushButton);
    this->AddControl(this->controlCount++, *button, 0);
    button->Load(UI::buttonFolder, "Settings", id == 0 ? "SAVE" : (id == 1 ? "RIGHT" : "LEFT"), this->activePlayerBitfield, 0, false);
    return button;
}

void FilterGrid::SetButtonHandlers(PushButton& button) { //only save and the arrows come through here
    button.SetOnClickHandler(this->onArrowHandler, 0);
}

void FilterGrid::OnActivate() {
    this->titleBmg = BMG_FILTER_GRID + (this->showsEvents ? 1 : 0);
    MenuInteractable::OnActivate();
    this->LoadIcons();

    for(int i = 0; i < BUTTONS; ++i) {
        const bool isHidden = (i >= ITEM_BUTTONS) != this->showsEvents;
        this->buttons[i].isHidden = isHidden;
        this->buttons[i].manipulator.inaccessible = isHidden;
        if(!isHidden) this->Show(i);
    }
    this->prevPageId = static_cast<PageId>(PULPAGE_SETTINGS); //saving sends it elsewhere
    this->externControls[1]->SetMessage(BMG_SETTINGS_PAGE + Panel().PeekSheet(1));
    this->externControls[2]->SetMessage(BMG_SETTINGS_PAGE + Panel().PeekSheet(-1));
    const int first = this->showsEvents ? ITEM_BUTTONS : 0;
    this->buttons[first].SelectInitial(0);
    this->Explain(first);
}

//Like the options of the settings pages: a bright box in a gold frame when on, a dark one when off
void FilterGrid::Show(int button) {
    const bool on = !Panel().IsFiltered(button);
    PushButton& control = this->buttons[button];
    control.layout.GetPaneByName("color_yajirushi")->alpha = on ? 255 : 60;
    ChangeImage(control, "state", on ? "ug_on.tpl" : "ug_off.tpl");
    //Ours and the events are in the UI assets, the items of the game come from the disc
    if(button >= DISC_ICONS) ChangeImage(control, "color_yajirushi", ICONS[button]);
}

//The bottom line says what the button does, with the texts of the settings pages
void FilterGrid::Explain(int button) {
    const bool isEvent = button >= ITEM_BUTTONS;
    const u32 category = isEvent ? Settings::SETTINGSTYPE_EVENTS : Settings::SETTINGSTYPE_ITEMS1 + button / 6;
    const u32 row = isEvent ? button - ITEM_BUTTONS : button % 6;
    this->bottomText->SetMessage(BMG_RADIO_SETTINGS + (category << 12) + ((row + 1) << 8) + (Panel().IsFiltered(button) ? 1 : 0));
}

void FilterGrid::OnToggle(PushButton& button, u32 hudSlotId) {
    Panel().ToggleFilter(button.buttonId);
    this->Show(button.buttonId);
    this->Explain(button.buttonId);
}

void FilterGrid::OnSelect(PushButton& button, u32 hudSlotId) {
    this->Explain(button.buttonId);
}

void FilterGrid::OnBack(u32 hudSlotId) {
    Panel().ShowSheet(Settings::SETTINGSTYPE_FILTERS);
    this->LoadPrevPage(*this->externControls[0]); //the save button
}

//The two grids are pages among those of the settings, and the arrows go through all of them
void FilterGrid::OnArrow(PushButton& button, u32 hudSlotId) {
    if(&button == this->externControls[0]) {
        Panel().SaveFrom(*this, button);
        return;
    }
    const int sheet = Panel().PeekSheet(&button == this->externControls[1] ? 1 : -1);
    Panel().ShowSheet(sheet);
    if(sheet == Settings::SETTINGSTYPE_ITEMS1 || sheet == Settings::SETTINGSTYPE_EVENTS) {
        this->showsEvents = sheet == Settings::SETTINGSTYPE_EVENTS;
        this->nextPageId = static_cast<PageId>(this->pageId);
    }
    else this->nextPageId = static_cast<PageId>(PULPAGE_SETTINGS);
    this->EndStateAnimated(0, button.GetAnimationFrameSize());
}

int FilterGrid::GetActivePlayerBitfield() const {
    return this->activePlayerBitfield;
}

int FilterGrid::GetPlayerBitfield() const {
    return this->playerBitfield;
}

ManipulatorManager& FilterGrid::GetManipulatorManager() {
    return this->controlsManipulatorManager;
}

}//namespace UI
}//namespace Pulsar

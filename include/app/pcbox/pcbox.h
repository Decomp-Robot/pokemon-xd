#ifndef INCLUDE_APP_PCBOX_PCBOX_H
#define INCLUDE_APP_PCBOX_PCBOX_H

#include <Pokemon.h>
#include <item.h>
#include <types.h>

struct PCStorageBox {
    static const int PokemonCount = 30;
    static const int NameLength = 9;

    u16 name[NameLength];
    Pokemon pokemon[PokemonCount];
};

struct PCStorageRecord {
    static const int BoxCount = 8;
    static const int ItemSlotCount = 235;

    PCStorageBox boxes[BoxCount];
    ItemSlot items[ItemSlotCount];
    u32 selectedBox;
    u32 spare[16];
};

class PCBOX {
public:
    static const int PokemonBoxCount = PCStorageRecord::BoxCount;
    static const int PokemonPerBox = PCStorageBox::PokemonCount;
    static const int BoxNameLength = PCStorageBox::NameLength;
    static const int BoxNameMaxLength = PCStorageBox::NameLength - 1;
    static const int ItemSlotCount = PCStorageRecord::ItemSlotCount;

    static PCBOX* getPointer();
    void setLastScrolledBox(signed char box);
    void init();
    void debugPokemonSetup();
    void debugPokemonSetupFull();
    bool isPokemonFull();
    signed char getPokemonBoxNbEmptySlot(signed char box);
    signed char getPokemonBoxNbUsedSlot(signed char box);
    u16* getPokemonBoxName(signed char box);
    bool addPokemon(Pokemon* pokemon);
    bool addPokemon(Pokemon* pokemon, signed char box);
    bool delPokemon(signed char box, signed char slot);
    bool setPokemon(Pokemon* pokemon, signed char box, signed char slot);
    Pokemon* getPokemon(signed char box, signed char slot);

private:
    void initBoxes();
    static signed char sLastScrolledBox;
    PCStorageRecord mStorage;
};

inline void PCBOX::setLastScrolledBox(signed char box)
{
    sLastScrolledBox = box;
}

extern "C" {
void pcboxDebugPokemonSetupFull(void);
void pcboxDebugPokemonSetup(void);
bool pcboxSwapItemSlot(PCStorageRecord* storage, s16 first, s16 second);
u16 pcboxGetItemCapacity(PCStorageRecord* storage, u16 itemID);
u16 pcboxDelItem(PCStorageRecord* storage, u16 itemID, u16 quantity);
u16 pcboxAddItem(PCStorageRecord* storage, u16 itemID, u16 quantity);
ItemSlot* pcboxGetItem(PCStorageRecord* storage, s16 slot);
s32 pcboxGetNbItemSlot(PCStorageRecord* storage);
s32 pcboxGetNbPokemonBox(void);
s8 pcboxGetPokemonBoxNbEmptySlot(PCStorageRecord* storage, s8 box);
s32 pcboxSetPokemonBoxName(PCStorageRecord* storage, s8 box, const u16* name);
u16* pcboxGetPokemonBoxName(PCStorageRecord* storage, s8 box);
s32 pcboxAddPokemon(PCStorageRecord* storage, Pokemon* pokemon, s8 box);
void pcboxInit(PCStorageRecord* storage);
void pcboxSetStatus(void* storage, u16 field, s32 value);
s32 pcboxGetStatus(void* storage, u16 field, u16 index);
}

#endif

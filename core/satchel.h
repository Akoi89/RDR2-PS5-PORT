/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 theghostonline
 *
 * satchel.h: putting things into the satchel and taking them out. How the game wants its slots filled
 * is from Evasion3356/Rampagio (MIT, THIRD_PARTY_NOTICES.md). */
#ifndef PORT_SATCHEL_H
#define PORT_SATCHEL_H

#include "game.h"

static uint32_t hash_of(const char *s)
{
    uint32_t h = 0;
    for (; *s; s++) {
        h += (uint8_t)(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s);
        h += h << 10, h ^= h >> 6;
    }
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}

static int satchel(void) { return _INVENTORY_IS_USING_BACKUP_INVENTORY() ? 5 : 1; }
static int carried(uint32_t thing) { return _INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(satchel(), thing, 0); }

/* Gives how many more there are now. */
static int satchel_add(uint32_t thing, int amount)
{
    static uint32_t character, wardrobe, in_wardrobe, in_satchel, currency, upgrade, clothing, none;
    if (!character)
        character = hash_of("character"), wardrobe = hash_of("wardrobe"), in_wardrobe = hash_of("slotid_wardrobe"),
        in_satchel = hash_of("slotid_satchel"), currency = hash_of("slotid_currency"), upgrade = hash_of("upgrade"),
        clothing = hash_of("clothing"), none = hash_of("slotid_none");
    const int bag = satchel();
    uint64_t info[8] = {0}, root[4] = {0}, me[4] = {0}, slot_[5] = {0}, own[4] = {0};
    if (!_ITEMDATABASE_IS_KEY_VALID(thing, 0))
        return 0;
    const uint32_t kind = ITEMDATABASE_FILLOUT_ITEM_INFO(thing, info) ? (uint32_t)info[2] : 0;
    INVENTORY_GET_GUID_FROM_ITEMID(bag, root, character, none, me);
    for (int i = 0; i < 4; i++)
        slot_[i] = me[i];
    if (kind != upgrade && kind != clothing && _INVENTORY_FITS_SLOT_ID(thing, in_satchel))
        slot_[4] = in_satchel;
    else if (kind == upgrade || (kind == clothing && !_INVENTORY_FITS_SLOT_ID(thing, in_wardrobe))) {
        const uint32_t as_upgrade = hash_of("slotid_upgrade");
        if (kind == upgrade && _INVENTORY_FITS_SLOT_ID(thing, as_upgrade))
            slot_[4] = as_upgrade;
        else
            INVENTORY_GET_GUID_FROM_ITEMID(bag, me, wardrobe, in_wardrobe, slot_), slot_[4] = _GET_DEFAULT_ITEM_SLOT_INFO(thing, wardrobe);
    } else
        slot_[4] = _INVENTORY_FITS_SLOT_ID(thing, in_wardrobe) ? in_wardrobe : _INVENTORY_FITS_SLOT_ID(thing, currency) ? currency
                                                                             : _GET_DEFAULT_ITEM_SLOT_INFO(thing, character);
    if (!_INVENTORY_IS_GUID_VALID(slot_))
        return 0;
    INVENTORY_GET_GUID_FROM_ITEMID(bag, slot_, thing, (uint32_t)slot_[4], own);
    const int before = carried(thing);
    _INVENTORY_ADD_ITEM_WITH_GUID(bag, own, slot_, thing, (uint32_t)slot_[4], amount, 752097756u /* what the game's scripts give */);
    return carried(thing) - before;
}

/* What is used comes back: looks at a few of the food, tonics, herbs and tobacco every frame. */
static void tick_supplies(void)
{
    enum { MOST = 260 };
    static int next, had[MOST];
    const int first = L_ITEMS[0].first, all = L_ITEMS[3].first + L_ITEMS[3].count - first;
    for (int k = 0; k < 10; k++, next = (next + 1) % (all < MOST ? all : MOST)) {
        const uint32_t thing = ITEMS[first + next].hash;
        const int now = carried(thing), missing = had[next] - 1 - now;
        had[next] = now + 1; /* 0: never looked */
        if (missing > 0 && missing < 4)
            had[next] += satchel_add(thing, missing);
    }
}
static void set_supplies(int on) { (void)on; }

#endif

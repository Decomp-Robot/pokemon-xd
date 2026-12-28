#include <fightTrainerAiCombo.h>

FightAiComboData comboid[] = {
    // FIGHT_AI_COMBO_ID_NONE
    { FIGHT_AI_COMBO_KIND_NONE, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_null, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_NIHONBARE_SOORAABIIMU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Nihonbare_Sooraabiimu_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_NIHONBARE_HONOO
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Nihonbare_Honoo_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_AMAGOI_KAMINARI
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Amagoi_Kaminari_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_AMAGOI_MIZU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Amagoi_Mizu_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_NIHONBARE_WHEZAABOORU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Nihonbare_Whezaabooru_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_AMAGOI_WHEZAABOORU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Amagoi_Whezaabooru_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_SUNAARASI_WHEZAABOORU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Sunaarasi_Whezaabooru_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_ARARE_WHEZAABOORU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Arare_Whezaabooru_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_KINOKONOHOUSI_KIAIPANTI
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Kinokonohousi_Kiaipanti_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_NEMURASE_YUMEKUI
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Nemurase_Yumekui_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_DAIBAKUHATU_KORAERU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Daibakuhatu_Koraeru_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_TEDASUKE_IRYOKU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Tedasuke_Iryoku_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_ZISIN_MAMORU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Zisin_Mamoru_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_HARADAIKO_ZIKOANZI
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Haradaiko_Zikoanzi_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_DAIBAKUHATU_DAIBAKUHATU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Daibakuhatu_Daibakuhatu_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_HURAHURADANSU_IREKAE
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_RESTRICTED,
      fightAiCombo_Hurahuradansu_Irekae_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_ZISIN_IREKAE
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_RESTRICTED,
      fightAiCombo_Zisin_Irekae_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_DAIBAKUHATU_IREKAE
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_RESTRICTED,
      fightAiCombo_Daibakuhatu_Irekae_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_STATUSUP_BATONTATTI
    { FIGHT_AI_COMBO_KIND_ONE_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_StatusUp_Batontatti_1, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_BATONTATTI_NEKODAMASI
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Batontatti_Nekodamasi_2, fightAiCombo_Batontatti_Nekodamasi_Continue },
    // FIGHT_AI_COMBO_ID_BATONTATTI_ZIKOANZI
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Batontatti_Zikoanzi_2, fightAiCombo_Batontatti_Zikoanzi_Continue },
    // FIGHT_AI_COMBO_ID_MAKIBISI_HOERU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Makibisi_Hoeru_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_KONRAN_DEFDOWN_PAIR
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Konran_DefDown_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_AMAIKAORI_HUBUKI_PAIR
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Amaikaori_Hubuki_2, fightAiCombo_Amaikaori_Hubuki_Continue },
    // FIGHT_AI_COMBO_ID_NIHONBARE_ASANOHIZASI
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Nihonbare_Asanohizasi_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_NIHONBARE_IREKAE
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_RESTRICTED,
      fightAiCombo_Nihonbare_Irekae_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_AMAGOI_IREKAE
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_RESTRICTED,
      fightAiCombo_Amagoi_Irekae_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_SUNAARASI_IREKAE
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_RESTRICTED,
      fightAiCombo_Sunaarasi_Irekae_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_SUKIRUSUWAPPU_IREKAE_PAIR
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Sukirusuwappu_Irekae_2, fightAiCombo_Sukirusuwappu_Irekae_Continue },
    // FIGHT_AI_COMBO_ID_KONOYUBITOMARE_STATUSUP
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Konoyubitomare_StatusUp_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_KONOYUBITOMARE_KIAIPANTI
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Konoyubitomare_Kiaipanti_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_HOROBINOUTA_IREKAE
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_RESTRICTED,
      fightAiCombo_Horobinouta_Irekae_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_DOKUDOKU_KARAGENKI
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Dokudoku_Karagenki_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_HONOO_IREKAE
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_RESTRICTED,
      fightAiCombo_Honoo_Irekae_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_HOROBINOUTA_IREKAE2
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_RESTRICTED,
      fightAiCombo_Horobinouta_Irekae2_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_IBARU_IREKAE
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_RESTRICTED,
      fightAiCombo_Ibaru_Irekae_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_HAKAIKOUSEN_HOERU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Hakaikousen_Hoeru_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_DAIBAKUHATU_HOROBINOUTA
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Daibakuhatu_Horobinouta_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_MIGAWARI_KISIKAISEI
    { FIGHT_AI_COMBO_KIND_ONE_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Migawari_Kisikaisei_1, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_TORIKKU_KODAWARIHATIMAKI
    { FIGHT_AI_COMBO_KIND_ONE_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Torikku_Kodawarihatimaki_1, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_KONRAN_DEFDOWN_SOLO
    { FIGHT_AI_COMBO_KIND_ONE_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Konran_DefDown_1, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_AMAIKAORI_HUBUKI_SOLO
    { FIGHT_AI_COMBO_KIND_ONE_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Amaikaori_Hubuki_1, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_SUKIRUSUWAPPU_IREKAE_SOLO
    { FIGHT_AI_COMBO_KIND_ONE_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Sukirusuwappu_Irekae_1, fightAiCombo_Sukirusuwappu_Irekae_Continue },
    // FIGHT_AI_COMBO_ID_DARKWEATHER_DARKIRYOKU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Darkweather_DarkIryoku_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_DARKMIST_DARKPANIC
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Darkmist_Darkpanic_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_DARKMIST_DARKHOLD
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Darkmist_Darkhold_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_DARKMIST_DARKEND
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Darkmist_Darkend_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_DARKDOWN_PHYATKIRYOKU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_Darkdown_PhyatkIryoku_2, fightAiCombo_null_Continue },
    // FIGHT_AI_COMBO_ID_DARKWEATHER_WHEZAABOORU
    { FIGHT_AI_COMBO_KIND_TWO_POKEMON, FIGHT_AI_COMBO_ORDER_EITHER,
      fightAiCombo_DarkWeather_Whezaabooru_2, fightAiCombo_null_Continue },
};

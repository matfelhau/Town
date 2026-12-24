#pragma once
// Bilder som lages mens spillet går, sendes til skjermkortet én gang.

#include "Engine/Texture2D.h"

/** Som UpdateResource, men uten at en kopi blir liggende i vanlig minne. Bildeark, bakke og vann er flere hundre MB. Merket må settes først her: med det tømmer Unlock bildet. Skal det endres senere, må det gå gjennom UpdateTextureRegions. */
inline void SendBilde(UTexture2D* T) { T->GetPlatformData()->Mips[0].BulkData.SetBulkDataFlags(BULKDATA_SingleUse); T->UpdateResource(); }

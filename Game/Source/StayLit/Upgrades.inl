// Perks, gun upgrades and drops. Included by Ward.cpp after BossWave.inl. Perk bits and note kinds are in Infected.h.
void ARunner::Credit(AHollow* Z,bool Head){Eliminations++;Personal+=Z->Worth;Earn(Z->Heavy()?300:Head?80:60,true);}
void ARunner::Note_Implementation(uint8,int32){}
void AField::MaybeDrop(AHollow*){}
void AField::Collect(ARunner*,ADrop*){}
template<class FT,class FC,class FR> static void DrawUpgradeHud(ARunner* P,AField* S,float W,float H,float F,const FT& Text,const FC& Centered,const FR& Rect){}

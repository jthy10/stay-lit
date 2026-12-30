// Lobbed acid, acid pools, blasts and what they look like. Included by Ward.cpp before Director.inl.
// EEffect is in Infected.h.
void AField::Effect_Implementation(uint8,FVector_NetQuantize,FVector_NetQuantize,float){}
void AField::Lob(const FVector&,const FVector&,float,float,int32,bool){}
void AField::Blast(const FVector&,float,int32,int32,ARunner*,AHollow*){}
void AField::StepHazards(float){}
void AField::ClearHazards(){Lobs.Reset();Acids.Reset();}
int32 AField::Summon(const FVector&,int32){return 0;}

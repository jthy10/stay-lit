// Spitter, screamer and bloater. Included by Infected.cpp. Titans are passed on to Bosses.inl.
void AHollow::Tricked(){}
bool AHollow::SpecialStep(float D,AField* S){return Kind==Titan&&TitanStep(D,S);}
void AHollow::SpecialDress(){if(Kind==Titan)TitanDress();}
void AHollow::SpecialLook(float D){if(Kind==Titan)TitanLook(D);}
void AHollow::SpecialDeath(AField* S){if(Kind==Titan)TitanDeath(S);}

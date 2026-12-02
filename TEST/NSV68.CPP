#include "NSVOID.H"
#include <stdio.h>
int main(){ nsVoidArray a; int x=1,y=2,z=3; if(!a.AppendElement(&x)||!a.AppendElement(&y)||!a.InsertElementAt(&z,1))return 1; if(a.Count()!=3||a.ElementAt(1)!=&z||a.IndexOf(&y)!=2)return 2; if(!a.RemoveElement(&z)||a.Count()!=2||a.ElementAt(1)!=&y)return 3; a.Clear(); if(a.Count()!=0)return 4; puts("M7 original nsVoidArray PASS"); return 0; }

/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: OServer.h
For more information see https://github.com/RePag-net/ServerSc

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files(the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and /or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions :

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
******************************************************************************/
#pragma once
//-------------------------------------------------------------------------------------------------------------------------------------------
class COServer : public COBasisServer
{
  friend void __vectorcall frTimerStart(void);
  friend void CALLBACK Timer_DBAusgleichen(void* pvParam, bool bTimerOrWaitFired);
	friend void __vectorcall frAufgabeExtern(COProtokollServer* pRePagServer, USHORT& usAufgabe, USHORT& usVersion);
	friend void __vectorcall frAufgabeIntern(COProtokollServer* pRePagServer, USHORT& usAufgabe);

private: 
	void __vectorcall DBTabelleLesen(COProtokollServer* pRePagServer);

	void __vectorcall TabTest(COProtokollServer* pRePagServer);

protected:

public:
	bool __vectorcall COServerV(_In_ bool bInit, _In_ bool bDoppelA, _In_ bool bServer_2A, _In_z_ char* c6AusgleichenA, _In_z_ char* c6OptimierenA);
	VMEMORY __vectorcall COFreiV(void);

};
//-------------------------------------------------------------------------------------------------------------------------------------------
COServer* __vectorcall COServerV(_In_ bool bInit, _In_ bool bDoppel, _In_ bool bServer_2, _In_z_ char* c6Ausgleichen, _In_z_ char* c6Optimieren);
extern COServer* vServer;
//-------------------------------------------------------------------------------------------------------------------------------------------
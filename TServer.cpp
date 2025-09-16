/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: TServer.cpp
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
#include "HServerSc.h"
#include "TServer.h"
#include "OServer.h"
//-------------------------------------------------------------------------------------------------------------------------------------------
DWORD WINAPI thServerSitzGultig(void* pvParam)
{
#ifndef HCORE
	void* pvIterator; void* pvLoschen; COList* vlstLogout = COListV(vmServer, false); COTime zDifferenz;
	while(!((STTHSitzGultig*)pvParam)->bEnde){
		pvIterator = vthlstBenutzer->ThIteratorToBegin_Lock(); pvLoschen = nullptr; zDifferenz.Now(); zDifferenz -= SV_SITZUNGGULTIG;
		while(pvIterator){
			if(((STBenutzer*)vthlstBenutzer->Element(pvIterator))->bServer_2 == pBasisServer->bServer_2){
				if(((STBenutzer*)vthlstBenutzer->Element(pvIterator))->ucProgramm == PR_CLIENT_C){
					if(*((STBenutzer*)vthlstBenutzer->Element(pvIterator))->vzLetzteAktion < zDifferenz){
						STLogout* vstLogout = (STLogout*)VMBlock(vmServer, sizeof(STLogout));
						MemCopy(vstLogout->bit128Sitzung, ((STBenutzer*)vthlstBenutzer->Element(pvIterator))->bit128Sitzung, BY_BIT128);
						vstLogout->ulBenutzer = ((STBenutzer*)vthlstBenutzer->Element(pvIterator))->ulNummer;
						vstLogout->ucProgramm = ((STBenutzer*)vthlstBenutzer->Element(pvIterator))->ucProgramm;
						VMFrei(vmServer, ((STBenutzer*)vthlstBenutzer->Element(pvIterator))->stSockAdresse.vbSockaddr);
						VMFreiV(((STBenutzer*)vthlstBenutzer->Element(pvIterator))->vzAnmeldung);
						VMFreiV(((STBenutzer*)vthlstBenutzer->Element(pvIterator))->vzLetzteAktion);
						vlstLogout->ToEnd(vstLogout);
						vthlstBenutzer->DeleteElement(pvIterator, pvLoschen, true);
					}
				}
			}
			vthlstBenutzer->NextElement(pvIterator, pvLoschen);
		}
		vthlstBenutzer->ThIteratorEnd();

		if(vlstLogout->Number()){
			STTHExternSystemAbmeldung* thstExternSystemAbmeldung;
			thstExternSystemAbmeldung = (STTHExternSystemAbmeldung*)VMBlock(sizeof(STTHExternSystemAbmeldung));
			thstExternSystemAbmeldung->ulGrosse = vlstLogout->Number() * 4;
			thstExternSystemAbmeldung->cstLogout = VMBlock(thstExternSystemAbmeldung->ulGrosse);
			thstExternSystemAbmeldung->hThread = CreateThread(NULL, 0, thExternSystemAbmeldung, thstExternSystemAbmeldung, CREATE_SUSPENDED, NULL);
			SetThreadPriority(thstExternSystemAbmeldung->hThread, THREAD_PRIORITY_IDLE);

			pvIterator = vlstLogout->IteratorToBegin(); ULONG ulPosition = 0;
			while(pvIterator){
				if(pBasisServer->BDoppel){
					STTHServer2Abmeldung* thstServer2Abmeldung = (STTHServer2Abmeldung*)VMBlock(sizeof(STTHServer2Abmeldung));
					MemCopy(thstServer2Abmeldung->bit128Sitzung, ((STLogout*)vlstLogout->Element(pvIterator))->bit128Sitzung, BY_BIT128);
					thstServer2Abmeldung->ulBenutzer = ((STLogout*)vlstLogout->Element(pvIterator))->ulBenutzer;
					thstServer2Abmeldung->ucProgramm = ((STLogout*)vlstLogout->Element(pvIterator))->ucProgramm;
					thstServer2Abmeldung->hThread = CreateThread(NULL, 0, thServer2Abmeldung, thstServer2Abmeldung, CREATE_SUSPENDED, NULL);
					SetThreadPriority(thstServer2Abmeldung->hThread, THREAD_PRIORITY_LOWEST);
					ResumeThread(thstServer2Abmeldung->hThread);
				}

				MemCopy(&thstExternSystemAbmeldung->cstLogout[ulPosition], &((STLogout*)vlstLogout->Element(pvIterator))->bit128Sitzung, BY_BIT128);
				ulPosition += BY_BIT128;
				vlstLogout->DeleteFirstElement(pvIterator, true);
			}
			ResumeThread(thstExternSystemAbmeldung->hThread);
		}
		SuspendThread(((STTHSitzGultig*)pvParam)->hThread);
	}
	VMFreiV(vlstLogout);
#endif
	return NULL;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
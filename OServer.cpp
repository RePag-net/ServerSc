/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: OServer.cpp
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
#include "OServer.h"
#include "TServer.h"
//-------------------------------------------------------------------------------------------------------------------------------------------
COServer* vServer = nullptr;
//-------------------------------------------------------------------------------------------------------------------------------------------
COServer* __vectorcall COServerV(_In_ bool bInit, _In_ bool bDoppel, _In_ bool bServer_2, _In_z_ char* c6Ausgleichen, _In_z_ char* c6Optimieren)
{
 vServer = (COServer*)VMBlock(vmServer, sizeof(COServer));
 vServer->COServerV(bInit, bDoppel, bServer_2, c6Ausgleichen, c6Optimieren);
 return vServer;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void CALLBACK Timer_DBCache(void* pvParam, bool bTimerOrWaitFired)
{
  if(ResumeThread(vthstDBCacheLoschen->hThread) == -1){
    vthstDBCacheLoschen = (STTHDBCacheLoschen*)VMBlock(vmServer, sizeof(STTHDBCacheLoschen));
    vthstDBCacheLoschen->hThread = CreateThread(NULL, 0, thDBCacheLoschen, vthstDBCacheLoschen, CREATE_SUSPENDED, NULL);
    SetThreadPriority(vthstDBCacheLoschen->hThread, THREAD_PRIORITY_IDLE);
    ResumeThread(vthstDBCacheLoschen->hThread);

    LogEintrag_Server(pBasisServer->asName, "DBCacheLoschen ausgefallen - Neustart");
  }
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void CALLBACK Timer_DBSynchron(void* pvParam, bool bTimerOrWaitFired)
{
  TryEnterCriticalSection(&csDBSynchron);
  if(bDBSynchron){ LeaveCriticalSection(&csDBSynchron);
    if(ResumeThread(vthstDBSynchron->hThread) == -1){
      vthstDBSynchron = (STTHDBSynchron*)VMBlock(vmServer, sizeof(STTHDBSynchron));
      vthstDBSynchron->hThread = CreateThread(NULL, 0, thDBSynchron, vthstDBSynchron, CREATE_SUSPENDED, NULL);
      SetThreadPriority(vthstDBSynchron->hThread, THREAD_PRIORITY_ABOVE_NORMAL);
      ResumeThread(vthstDBSynchron->hThread);

      LogEintrag_Server(pBasisServer->asName, "DBSynchron ausgefallen - Neustart");
    }
  }
  else LeaveCriticalSection(&csDBSynchron);
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void CALLBACK Timer_DBAusgleichen(void* pvParam, bool bTimerOrWaitFired)
{
  COTime* vzZeit = COTimeV(); COStringA* vasZeit = COStringAV(); vzZeit->Now()->StrTime(vasZeit)->ShortRight(3); 
	if(*vasZeit == vServer->c6Ausgleichen) vServer->DBAusgleichen(NULL);
	if(*vasZeit == vServer->c6Optimieren) vServer->DBStartOptimierung(NULL);
  VMFreiV(vzZeit); VMFreiV(vasZeit);
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall frTimerStart(void)
{
  CreateTimerQueueTimer(&vServer->htDBCache, hTimerQueue, (WAITORTIMERCALLBACK)Timer_DBCache, NULL, 10000, 300000, 0);
  CreateTimerQueueTimer(&vServer->htDBSynchron, hTimerQueue, (WAITORTIMERCALLBACK)Timer_DBSynchron, NULL, 10000, DB_SYNCHRONWARTEN, 0);
  CreateTimerQueueTimer(&vServer->htDBAusgleichen, hTimerQueue, (WAITORTIMERCALLBACK)Timer_DBAusgleichen, NULL, 10000, 60000, 0);
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void CALLBACK Timer_SitzungGultig(void* pvParam, bool bTimerOrWaitFired)
{
 if(ResumeThread(thstSitzGultig->hThread) == -1){
   thstSitzGultig = (STTHSitzGultig*)VMBlock(vmServer, sizeof(STTHSitzGultig));
	 thstSitzGultig->bEnde = false;
   thstSitzGultig->hThread = CreateThread(NULL, 0, thServerSitzGultig, thstSitzGultig, CREATE_SUSPENDED, NULL);
   SetThreadPriority(thstSitzGultig->hThread, THREAD_PRIORITY_IDLE);
   ResumeThread(thstSitzGultig->hThread);

   LogEintrag_Server(pBasisServer->asName, "Sitzungskontrolle ausgefallen - Neustart");
 }
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall frAufgabeIntern(COProtokollServer* pRePagServer, USHORT& usAufgabe)
{
	char c2Ungultig[2]; *(PUSHORT)&c2Ungultig = 0; char c46IPBuffer[46]; COStringA asEintrag;
	WSABUF wsaBuffer; wsaBuffer.buf = c2Ungultig; wsaBuffer.len = 2;
	pBasisServer->WSASenden_Overlapped(pRePagServer, wsaBuffer);

  if(!pRePagServer->bIPV6){
    ULONG ulSockaddr = ((sockaddr_in*)pRePagServer->pstSockAdresse->vbSockaddr)->sin_addr.s_addr;
    if(vServer->stServer.stSockaddrIV4_1.vbSockaddr && ((sockaddr_in*)vServer->stServer.stSockaddrIV4_1.vbSockaddr)->sin_addr.s_addr == ulSockaddr)
      MemCopy(pRePagServer->bit128Core_Client, pBasisServer->vstProgServer[SRV_PROGSERVER].bit128Core_1, BY_BIT128);
    else if(vServer->stServer.stSockaddrIV4_2.vbSockaddr && ((sockaddr_in*)vServer->stServer.stSockaddrIV4_2.vbSockaddr)->sin_addr.s_addr == ulSockaddr)
      MemCopy(pRePagServer->bit128Core_Client, pBasisServer->vstProgServer[SRV_PROGSERVER].bit128Core_2, BY_BIT128);
    else if(vServer->stAdminServer.stSockaddrIV4_1.vbSockaddr && ((sockaddr_in*)vServer->stAdminServer.stSockaddrIV4_1.vbSockaddr)->sin_addr.s_addr == ulSockaddr)
      MemCopy(pRePagServer->bit128Core_Client, pBasisServer->stAdminServer.bit128Core_1, BY_BIT128);
    else if(vServer->stAdminServer.stSockaddrIV4_2.vbSockaddr && ((sockaddr_in*)vServer->stAdminServer.stSockaddrIV4_2.vbSockaddr)->sin_addr.s_addr == ulSockaddr)
      MemCopy(pRePagServer->bit128Core_Client, pBasisServer->stAdminServer.bit128Core_2, BY_BIT128);
    else if(vServer->stLoginServer.stSockaddrIV4_1.vbSockaddr && ((sockaddr_in*)vServer->stLoginServer.stSockaddrIV4_1.vbSockaddr)->sin_addr.s_addr == ulSockaddr)
      MemCopy(pRePagServer->bit128Core_Client, pBasisServer->stLoginServer.bit128Core_1, BY_BIT128);
    else if(vServer->stLoginServer.stSockaddrIV4_2.vbSockaddr && ((sockaddr_in*)vServer->stLoginServer.stSockaddrIV4_2.vbSockaddr)->sin_addr.s_addr == ulSockaddr)
      MemCopy(pRePagServer->bit128Core_Client, pBasisServer->stLoginServer.bit128Core_2, BY_BIT128);
  }
  else{
    char c46EigeneIPNummer[46]; ZeroMem(c46EigeneIPNummer, 46); char c46EmpfangeneIPNummer[46]; ZeroMem(c46EmpfangeneIPNummer, 46);
    InetNtop(AF_INET6, &((sockaddr_in6*)pRePagServer->pstSockAdresse->vbSockaddr)->sin6_addr, c46EmpfangeneIPNummer, 46);
    if(vServer->stServer.stSockaddrIV6_1.vbSockaddr && !StrCompare(c46EmpfangeneIPNummer, 46,
              inet_ntop(AF_INET6, &((sockaddr_in6*)vServer->stServer.stSockaddrIV6_1.vbSockaddr)->sin6_addr, c46EigeneIPNummer, 46), 46))
      MemCopy(pRePagServer->bit128Core_Client, pBasisServer->vstProgServer[SRV_PROGSERVER].bit128Core_1, BY_BIT128);
    else if(vServer->stServer.stSockaddrIV6_2.vbSockaddr && !StrCompare(c46EmpfangeneIPNummer, 46,
              inet_ntop(AF_INET6, &((sockaddr_in6*)vServer->stServer.stSockaddrIV6_2.vbSockaddr)->sin6_addr, c46EigeneIPNummer, 46), 46))
      MemCopy(pRePagServer->bit128Core_Client, pBasisServer->vstProgServer[SRV_PROGSERVER].bit128Core_2, BY_BIT128);
    else if(vServer->stAdminServer.stSockaddrIV6_1.vbSockaddr && !StrCompare(c46EmpfangeneIPNummer, 46,
              inet_ntop(AF_INET6, &((sockaddr_in6*)vServer->stAdminServer.stSockaddrIV6_1.vbSockaddr)->sin6_addr, c46EigeneIPNummer, 46), 46))
      MemCopy(pRePagServer->bit128Core_Client, pBasisServer->stAdminServer.bit128Core_1, BY_BIT128);
    else if(vServer->stAdminServer.stSockaddrIV6_2.vbSockaddr && !StrCompare(c46EmpfangeneIPNummer, 46,
              inet_ntop(AF_INET6, &((sockaddr_in6*)vServer->stAdminServer.stSockaddrIV6_2.vbSockaddr)->sin6_addr, c46EigeneIPNummer, 46), 46))
      MemCopy(pRePagServer->bit128Core_Client, pBasisServer->stAdminServer.bit128Core_2, BY_BIT128);
    else if(vServer->stLoginServer.stSockaddrIV6_1.vbSockaddr && !StrCompare(c46EmpfangeneIPNummer, 46,
              inet_ntop(AF_INET6, &((sockaddr_in6*)vServer->stLoginServer.stSockaddrIV6_1.vbSockaddr)->sin6_addr, c46EigeneIPNummer, 46), 46))
      MemCopy(pRePagServer->bit128Core_Client, pBasisServer->stLoginServer.bit128Core_1, BY_BIT128);
    else if(vServer->stLoginServer.stSockaddrIV6_2.vbSockaddr && !StrCompare(c46EmpfangeneIPNummer, 46,
              inet_ntop(AF_INET6, &((sockaddr_in6*)vServer->stLoginServer.stSockaddrIV6_2.vbSockaddr)->sin6_addr, c46EigeneIPNummer, 46), 46))
      MemCopy(pRePagServer->bit128Core_Client, pBasisServer->stLoginServer.bit128Core_2, BY_BIT128);

  }

	switch(usAufgabe){
				case CS_SITZUNGSLISTE              : vServer->Sitzungsliste(pRePagServer); break;
				case CS_BENUTZERANMELDUNG          : vServer->BenutzerAnmeldung(pRePagServer); break;
				case CS_BENUTZERABMELDUNG          : vServer->BenutzerAbmeldung(pRePagServer); break;
				case CS_SERVER2ANMELDUNG           : vServer->Server2Anmeldung(pRePagServer); break;
				case CS_SERVER2ABMELDUNG           : vServer->Server2Abmeldung(pRePagServer); break;
				case CS_CLIENTWECHSEL              : vServer->ClientWechsel(pRePagServer); break;
				case CS_SITZUNGEN                  : vServer->Sitzungen(pRePagServer); break;
				case CS_VIRTUALMEMORY              : vServer->VirtualMemory(pRePagServer); break;
				case CS_DBTABELLELESEN             : vServer->DBTabelleLesen(pRePagServer); break;
				case CS_DBDATENSATZANDERN          : vServer->DBDatenSatzAndern(pRePagServer); break;
				case CS_DBDATENSATZEINFUGEN        : vServer->DBDatenSatzEinfugen(pRePagServer); break;
				case CS_DBDATENSATZMAXEINFUGEN     : vServer->DBDatenSatzMaxEinfugen(pRePagServer); break;
				case CS_DBDATENSATZLOSCHEN         : vServer->DBDatenSatzLoschen(pRePagServer); break;
				case CS_DBSYNCHRON                 : vServer->DBSynchron(pRePagServer); break;
				case CS_DBSTARTOPTIMIERUNG         : vServer->DBStartOptimierung(pRePagServer); break;
				case CS_DBAUSGLEICHEN              : vServer->DBAusgleichen(pRePagServer); break;
        case CS_CORECONNECT                : vServer->CoreConnect(pRePagServer); break;
		     
				default : asEintrag ="Unbekannte interne Aufgabe von "; ZeroMem(c46IPBuffer, 46);
					        if(!pRePagServer->bIPV6) asEintrag += inet_ntop(AF_INET, &((sockaddr_in*)pRePagServer->pstSockAdresse->vbSockaddr)->sin_addr, c46IPBuffer, 16);
									else asEintrag += inet_ntop(AF_INET6, &((sockaddr_in6*)pRePagServer->pstSockAdresse->vbSockaddr)->sin6_addr, c46IPBuffer, 46);
									LogEintrag_Server(pBasisServer->asName, asEintrag.c_Str());
	}

	if(pRePagServer->ucInfo > SF_KEINESITZUNG){
		char c11Zahl[11]; asEintrag = "Fehler in Interner-Funktion: "; asEintrag += ULONGtoCHAR(c11Zahl, usAufgabe);
		asEintrag += " /Fehlercode: "; asEintrag += ULONGtoCHAR(c11Zahl, pRePagServer->ucInfo); LogEintrag_Server(pBasisServer->asName, asEintrag.c_Str());
    pRePagServer->ucInfo = SF_UNBEKANNTEAUFGABE;
    pRePagServer->Senden();
	}
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall frAufgabeExtern(COProtokollServer* pRePagServer, USHORT& usAufgabe, USHORT& usVersion)
{
	char c46IPBuffer[46]; COStringA asEintrag;

	switch(usAufgabe){
			case CS_DBTABELLELESEN             : if(vServer->RechteKontrolle(pRePagServer, ZR_LESEN))
																							vServer->DBTabelleLesen(pRePagServer); break;
			case CS_DBDATENSATZANDERN          : if(vServer->RechteKontrolle(pRePagServer, ZR_ANDERN))
																							vServer->DBDatenSatzAndern(pRePagServer); break;
			case CS_DBDATENSATZEINFUGEN        : if(vServer->RechteKontrolle(pRePagServer, ZR_EINFUGEN))
																							vServer->DBDatenSatzEinfugen(pRePagServer); break;
			case CS_DBDATENSATZMAXEINFUGEN     : if(vServer->RechteKontrolle(pRePagServer, ZR_EINFUGEN))
																							vServer->DBDatenSatzMaxEinfugen(pRePagServer); break;
			case CS_DBDATENSATZLOSCHEN         : if(vServer->RechteKontrolle(pRePagServer, ZR_LOSCHEN))
																							vServer->DBDatenSatzLoschen(pRePagServer); break;
			case CS_BENUTZERANMELDUNG          : if(vServer->RechteKontrolle(pRePagServer, ZR_LESEN))
																							vServer->BenutzerAnmeldung(pRePagServer); break;
			case CS_BENUTZERABMELDUNG          : if(vServer->RechteKontrolle(pRePagServer, ZR_LESEN))
																							vServer->BenutzerAbmeldung(pRePagServer); break;

			default : asEintrag = "Unbekannte externe Aufgabe von "; ZeroMem(c46IPBuffer, 46);
								if(!pRePagServer->bIPV6) asEintrag += inet_ntop(AF_INET, &((sockaddr_in*)pRePagServer->pstSockAdresse->vbSockaddr)->sin_addr, c46IPBuffer, 16);
								else asEintrag += inet_ntop(AF_INET6, &((sockaddr_in6*)pRePagServer->pstSockAdresse->vbSockaddr)->sin6_addr, c46IPBuffer, 46);
								LogEintrag_Server(pBasisServer->asName, asEintrag.c_Str());
	}

	if(pRePagServer->ucInfo > SF_KEINESITZUNG){
		char c11Zahl[11]; asEintrag = "Fehler in Externer-Funktion: "; asEintrag += ULONGtoCHAR(c11Zahl, usAufgabe);
		asEintrag += ULONGtoCHAR(c11Zahl, usVersion); asEintrag += " /Fehlercode: "; asEintrag += ULONGtoCHAR(c11Zahl, pRePagServer->ucInfo);
		LogEintrag_Server(pBasisServer->asName, asEintrag.c_Str());
    pRePagServer->ucInfo = SF_UNBEKANNTEAUFGABE;
    pRePagServer->Senden();
	}
}
//-------------------------------------------------------------------------------------------------------------------------------------------
bool __vectorcall COServer::COServerV(_In_ bool bInit, _In_ bool bDoppelA, _In_ bool bServer_2A, _In_z_ char* c6AusgleichenA, _In_z_ char* c6OptimierenA)
{
  //Sleep(10000);

  BDoppel = bDoppelA; bServer_2 = bServer_2A;
	MemCopy(c6Ausgleichen, c6AusgleichenA, 6); MemCopy(c6Optimieren, c6OptimierenA, 6);

  HKEY hSchlussel = NULL; char pcDatabasePath[MAX_PATH]; DWORD dwBytes = MAX_PATH;
  if(!RegOpenKeyEx(HKEY_LOCAL_MACHINE, pcServiceSchlussel, 0, KEY_ALL_ACCESS, &hSchlussel)){
    if(!RegQueryValueEx(hSchlussel, "DatabasePath", 0, 0, (PBYTE)pcDatabasePath, &dwBytes)){
      MemCopy(&pcDatabasePath[dwBytes - 1], "\\", 2);
    }
    else return false;
  }
  else return false;

  HRSRC hResource = NULL;
  if(!(hResource = FindResource(NULL, MAKEINTRESOURCE(IDR_DBSERVER), RT_RCDATA))) return false;
  COBasisServerV(hResource, pcDatabasePath);

  pfnAufgabeIntern = frAufgabeIntern; pfnAufgabeExtern = frAufgabeExtern; pfnTimerStart = frTimerStart;

  DWORD lpMinimumWorkingSetSize, lpMaximumWorkingSetSize;
  HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, false, GetCurrentProcessId());
  lpMinimumWorkingSetSize = 12288000; lpMaximumWorkingSetSize = 17408000;
  SetProcessWorkingSetSize(hProcess, lpMinimumWorkingSetSize, lpMaximumWorkingSetSize);

  asName = "Server_"; char c11Zahl[11]; asName += ULONGtoCHAR(c11Zahl, (bServer_2 + 1));
  stAdminServer.asIPClient = asName;

	WSADATA wsaData; addrinfo* addrResult = NULL;
	addrinfo addrVorgabe = {0};
	addrVorgabe.ai_socktype = SOCK_STREAM;
	addrVorgabe.ai_protocol = IPPROTO_TCP;

  char c256HostName[256];
  if(WSAStartup(MAKEWORD(2, 2), &wsaData) == NULL) gethostname(c256HostName, 256);
  else return false;

  addrVorgabe.ai_family = AF_INET;
  if(!getaddrinfo(c256HostName, PORT_CORE_STR, &addrVorgabe, &addrResult)){
    stCoreServer.stSockaddrIV4_1.ulLange = (ULONG)addrResult->ai_addrlen;
    stCoreServer.stSockaddrIV4_1.vbSockaddr = VMBlock(vmServer, stCoreServer.stSockaddrIV4_1.ulLange);
    MemCopy(stCoreServer.stSockaddrIV4_1.vbSockaddr, addrResult->ai_addr, stCoreServer.stSockaddrIV4_1.ulLange);
    stCoreServer.stSockaddrIV4_2.vbSockaddr = nullptr; stCoreServer.stSockaddrIV4_2.ulLange = NULL;
   
    (((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_QUORRA, stCoreServer.bit128Core_1));
    freeaddrinfo(addrResult);
  }
  else{ stCoreServer.stSockaddrIV4_1.vbSockaddr = nullptr; stCoreServer.stSockaddrIV4_1.ulLange = NULL; }
  addrResult = nullptr;

  addrVorgabe.ai_family = AF_INET6;
  if(!getaddrinfo(c256HostName, PORT_CORE_STR, &addrVorgabe, &addrResult)){
    stCoreServer.stSockaddrIV6_1.ulLange = (ULONG)addrResult->ai_addrlen;
    stCoreServer.stSockaddrIV6_1.vbSockaddr = VMBlock(vmServer, stCoreServer.stSockaddrIV6_1.ulLange);
    MemCopy(stCoreServer.stSockaddrIV6_1.vbSockaddr, addrResult->ai_addr, stCoreServer.stSockaddrIV6_1.ulLange);
    stCoreServer.stSockaddrIV6_2.vbSockaddr = nullptr; stCoreServer.stSockaddrIV6_2.ulLange = NULL;
    
    if(!stCoreServer.stSockaddrIV4_1.vbSockaddr) (((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_QUORRA, stCoreServer.bit128Core_1));
    freeaddrinfo(addrResult);
  }
  else stCoreServer.stSockaddrIV6_1.vbSockaddr = nullptr;
  addrResult = nullptr;

  addrVorgabe.ai_family = AF_INET;
  if(!getaddrinfo(c256HostName, PORT_CORE_STR, &addrVorgabe, &addrResult)){
    stCoreServer.stSockaddrIV4_2.ulLange = (ULONG)addrResult->ai_addrlen;
    stCoreServer.stSockaddrIV4_2.vbSockaddr = VMBlock(vmServer, stCoreServer.stSockaddrIV4_2.ulLange);
    MemCopy(stCoreServer.stSockaddrIV4_2.vbSockaddr, addrResult->ai_addr, stCoreServer.stSockaddrIV4_2.ulLange);
    
    ((FnSelfCoreNumber*)vbProgInternA)[FN_SELFCORENUMBER](stCoreServer.bit128Core_2);
    freeaddrinfo(addrResult);
  }
  else{ stCoreServer.stSockaddrIV4_2.vbSockaddr = nullptr; stCoreServer.stSockaddrIV4_2.ulLange = NULL; }
  addrResult = nullptr;

  addrVorgabe.ai_family = AF_INET6;
  if(!getaddrinfo(c256HostName, PORT_CORE_STR, &addrVorgabe, &addrResult)){
    stCoreServer.stSockaddrIV6_2.ulLange = (ULONG)addrResult->ai_addrlen;
    stCoreServer.stSockaddrIV6_2.vbSockaddr = VMBlock(vmServer, stCoreServer.stSockaddrIV6_2.ulLange);
    MemCopy(stCoreServer.stSockaddrIV6_2.vbSockaddr, addrResult->ai_addr, stCoreServer.stSockaddrIV6_2.ulLange);
    
    ((FnSelfCoreNumber*)vbProgInternA)[FN_SELFCORENUMBER](stCoreServer.bit128Core_2);
    freeaddrinfo(addrResult);
  }
  else{ stCoreServer.stSockaddrIV6_2.vbSockaddr = nullptr; stCoreServer.stSockaddrIV6_2.ulLange = NULL; }
  addrResult = nullptr;

  stCoreServer.asIPClient = asName;
  InitializeCriticalSection(&stCoreServer.csServer);
  stCoreServer.usPort = PORT_CORE;
  stCoreServer.av16AES_CryptKeys = nullptr;
  stCoreServer.bServer_2 = false;

  vstProgServer = (STServer*)VMBlock(vmServer, sizeof(STServer) + 1);
	if(!bServer_2){
	  addrVorgabe.ai_family = AF_INET;
    if(!getaddrinfo(c256HostName, PORT_SERVER_STR, &addrVorgabe, &addrResult)){
      stServer.stSockaddrIV4_1.ulLange = (ULONG)addrResult->ai_addrlen;
      stServer.stSockaddrIV4_1.vbSockaddr = VMBlock(vmServer, stServer.stSockaddrIV4_1.ulLange);
      MemCopy(stServer.stSockaddrIV4_1.vbSockaddr, addrResult->ai_addr, stServer.stSockaddrIV4_1.ulLange);
      stServer.stSockaddrIV4_2.vbSockaddr = nullptr; stServer.stSockaddrIV4_2.ulLange = NULL;

      vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.ulLange = (ULONG)addrResult->ai_addrlen;
      vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.vbSockaddr = VMBlock(vmServer, vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.ulLange);
      MemCopy(vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.vbSockaddr, addrResult->ai_addr, vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.ulLange);
      vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.vbSockaddr = nullptr; vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.ulLange = NULL;
      
      ((FnSelfCoreNumber*)vbProgInternA)[FN_SELFCORENUMBER](stServer.bit128Core_1);
      MemCopy(vstProgServer[SRV_PROGSERVER].bit128Core_1, stServer.bit128Core_1, BY_BIT128);
      freeaddrinfo(addrResult);
    }
    else{ stServer.stSockaddrIV4_1.vbSockaddr = nullptr; stServer.stSockaddrIV4_1.ulLange = NULL;
          vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.vbSockaddr = nullptr; vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.ulLange = NULL; }
    addrResult = nullptr;

		addrVorgabe.ai_family = AF_INET6;
		if(!getaddrinfo(c256HostName, PORT_SERVER_STR, &addrVorgabe, &addrResult)){
			stServer.stSockaddrIV6_1.ulLange = (ULONG)addrResult->ai_addrlen;
			stServer.stSockaddrIV6_1.vbSockaddr = VMBlock(vmServer, stServer.stSockaddrIV6_1.ulLange);
			MemCopy(stServer.stSockaddrIV6_1.vbSockaddr, addrResult->ai_addr, stServer.stSockaddrIV6_1.ulLange);
      stServer.stSockaddrIV6_2.vbSockaddr = nullptr; stServer.stSockaddrIV6_2.ulLange = NULL;

			vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.ulLange = (ULONG)addrResult->ai_addrlen;
      vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.vbSockaddr = VMBlock(vmServer, vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.ulLange);
			MemCopy(vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.vbSockaddr, addrResult->ai_addr, vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.ulLange);
      vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.vbSockaddr = nullptr; vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.ulLange = NULL;

      if(!stServer.stSockaddrIV4_1.vbSockaddr){ ((FnSelfCoreNumber*)vbProgInternA)[FN_SELFCORENUMBER](stServer.bit128Core_1);
        MemCopy(vstProgServer[SRV_PROGSERVER].bit128Core_1, stServer.bit128Core_1, BY_BIT128); }
			freeaddrinfo(addrResult);
		}
    else{ stServer.stSockaddrIV6_1.vbSockaddr = nullptr; stServer.stSockaddrIV6_1.ulLange = NULL;
          vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.vbSockaddr = nullptr; vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.ulLange = NULL; }
    addrResult = nullptr;

    if(BDoppel){
      addrVorgabe.ai_family = AF_INET;
      if(!getaddrinfo(DNS_SERVER_2, PORT_SERVER_STR, &addrVorgabe, &addrResult)){
        stServer.stSockaddrIV4_2.ulLange = (ULONG)addrResult->ai_addrlen;
        stServer.stSockaddrIV4_2.vbSockaddr = VMBlock(vmServer, stServer.stSockaddrIV4_2.ulLange);
        MemCopy(stServer.stSockaddrIV4_2.vbSockaddr, addrResult->ai_addr, stServer.stSockaddrIV4_2.ulLange);

        vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.ulLange = (ULONG)addrResult->ai_addrlen;
        vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.vbSockaddr = VMBlock(vmServer, vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.ulLange);
        MemCopy(vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.vbSockaddr, addrResult->ai_addr, vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.ulLange);

        (((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_SERVER_2, vstProgServer[SRV_PROGSERVER].bit128Core_2));
        MemCopy(stServer.bit128Core_2, vstProgServer[SRV_PROGSERVER].bit128Core_2, BY_BIT128);
        freeaddrinfo(addrResult);
      }
      else{ stServer.stSockaddrIV4_2.vbSockaddr = nullptr; stServer.stSockaddrIV4_2.ulLange = NULL;
            vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.vbSockaddr = nullptr; vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.ulLange = NULL; }
      addrResult = nullptr;

      addrVorgabe.ai_family = AF_INET6;
      if(!getaddrinfo(DNS_SERVER_2, PORT_SERVER_STR, &addrVorgabe, &addrResult)){
        stServer.stSockaddrIV6_2.ulLange = (ULONG)addrResult->ai_addrlen;
        stServer.stSockaddrIV6_2.vbSockaddr = VMBlock(vmServer, stServer.stSockaddrIV6_2.ulLange);
        MemCopy(stServer.stSockaddrIV6_2.vbSockaddr, addrResult->ai_addr, stServer.stSockaddrIV6_2.ulLange);

        vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.ulLange = (ULONG)addrResult->ai_addrlen;
        vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.vbSockaddr = VMBlock(vmServer, vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.ulLange);
        MemCopy(vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.vbSockaddr, addrResult->ai_addr, vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.ulLange);

        if(!stServer.stSockaddrIV4_2.vbSockaddr){ (((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_SERVER_2, vstProgServer[SRV_PROGSERVER].bit128Core_2));
          MemCopy(stServer.bit128Core_2, vstProgServer[SRV_PROGSERVER].bit128Core_2, BY_BIT128); }
        freeaddrinfo(addrResult);
      }
      else{ stServer.stSockaddrIV6_2.vbSockaddr = nullptr; stServer.stSockaddrIV6_2.ulLange = NULL;
            vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.vbSockaddr = nullptr; vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.ulLange = NULL; }
      addrResult = nullptr;
    }
  }
	else{
    addrVorgabe.ai_family = AF_INET;
    if(!getaddrinfo(c256HostName, PORT_SERVER_STR, &addrVorgabe, &addrResult)){
      stServer.stSockaddrIV4_2.ulLange = (ULONG)addrResult->ai_addrlen;
      stServer.stSockaddrIV4_2.vbSockaddr = VMBlock(vmServer, stServer.stSockaddrIV4_2.ulLange);
      MemCopy(stServer.stSockaddrIV4_2.vbSockaddr, addrResult->ai_addr, stServer.stSockaddrIV4_2.ulLange);
      stServer.stSockaddrIV4_1.vbSockaddr = nullptr; stServer.stSockaddrIV4_1.ulLange = NULL;

      vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.ulLange = (ULONG)addrResult->ai_addrlen;
      vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.vbSockaddr = VMBlock(vmServer, vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.ulLange);
      MemCopy(vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.vbSockaddr, addrResult->ai_addr, vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.ulLange);
      vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.vbSockaddr = nullptr; vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.ulLange = NULL;
      
      ((FnSelfCoreNumber*)vbProgInternA)[FN_SELFCORENUMBER](stServer.bit128Core_2);
      MemCopy(vstProgServer[SRV_PROGSERVER].bit128Core_2, stServer.bit128Core_2, BY_BIT128);
      freeaddrinfo(addrResult);
    }
    else{ stServer.stSockaddrIV4_2.vbSockaddr = nullptr; stServer.stSockaddrIV4_2.ulLange = NULL;
          vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.vbSockaddr = nullptr; vstProgServer[SRV_PROGSERVER].stSockaddrIV4_2.ulLange = NULL; }
    addrResult = nullptr;

		addrVorgabe.ai_family = AF_INET6;
		if(!getaddrinfo(c256HostName, PORT_SERVER_STR, &addrVorgabe, &addrResult)){
			stServer.stSockaddrIV6_2.ulLange = (ULONG)addrResult->ai_addrlen;
			stServer.stSockaddrIV6_2.vbSockaddr = VMBlock(vmServer, stServer.stSockaddrIV6_2.ulLange);
			MemCopy(stServer.stSockaddrIV6_2.vbSockaddr, addrResult->ai_addr, stServer.stSockaddrIV6_2.ulLange);
      stServer.stSockaddrIV6_1.vbSockaddr = nullptr; stServer.stSockaddrIV6_1.ulLange = NULL;

      vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.ulLange = (ULONG)addrResult->ai_addrlen;
      vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.vbSockaddr = VMBlock(vmServer, vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.ulLange);
			MemCopy(vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.vbSockaddr, addrResult->ai_addr, vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.ulLange);
      vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.vbSockaddr = nullptr; vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.ulLange = NULL;

      if(!stServer.stSockaddrIV4_2.vbSockaddr){ ((FnSelfCoreNumber*)vbProgInternA)[FN_SELFCORENUMBER](stServer.bit128Core_2);
        MemCopy(vstProgServer[SRV_PROGSERVER].bit128Core_2, stServer.bit128Core_2, BY_BIT128); }
			freeaddrinfo(addrResult);
		}
    else{ stServer.stSockaddrIV6_2.vbSockaddr = nullptr; stServer.stSockaddrIV6_2.ulLange = NULL;
          vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.vbSockaddr = nullptr; vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.ulLange = NULL; }
    addrResult = nullptr;

    if(BDoppel){
      addrVorgabe.ai_family = AF_INET;
      if(!getaddrinfo(DNS_SERVER_1, PORT_SERVER_STR, &addrVorgabe, &addrResult)){
        stServer.stSockaddrIV4_1.ulLange = (ULONG)addrResult->ai_addrlen;
        stServer.stSockaddrIV4_1.vbSockaddr = VMBlock(vmServer, stServer.stSockaddrIV4_1.ulLange);
        MemCopy(stServer.stSockaddrIV4_1.vbSockaddr, addrResult->ai_addr, stServer.stSockaddrIV4_1.ulLange);

        vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.ulLange = (ULONG)addrResult->ai_addrlen;
        vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.vbSockaddr = VMBlock(vmServer, vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.ulLange);
        MemCopy(vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.vbSockaddr, addrResult->ai_addr, vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.ulLange);

        (((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_SERVER_1, vstProgServer[SRV_PROGSERVER].bit128Core_1));
        MemCopy(stServer.bit128Core_1, vstProgServer[SRV_PROGSERVER].bit128Core_1, BY_BIT128);
        freeaddrinfo(addrResult);
      }
      else{ stServer.stSockaddrIV4_1.vbSockaddr = nullptr; stServer.stSockaddrIV4_1.ulLange = NULL;
            vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.vbSockaddr = nullptr; vstProgServer[SRV_PROGSERVER].stSockaddrIV4_1.ulLange = NULL; }
      addrResult = nullptr;

      addrVorgabe.ai_family = AF_INET6;
      if(!getaddrinfo(DNS_SERVER_1, PORT_SERVER_STR, &addrVorgabe, &addrResult)){
        stServer.stSockaddrIV6_1.ulLange = (ULONG)addrResult->ai_addrlen;
        stServer.stSockaddrIV6_1.vbSockaddr = VMBlock(vmServer, stServer.stSockaddrIV6_1.ulLange);
        MemCopy(stServer.stSockaddrIV6_1.vbSockaddr, addrResult->ai_addr, stServer.stSockaddrIV6_1.ulLange);

        vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.ulLange = (ULONG)addrResult->ai_addrlen;
        vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.vbSockaddr = VMBlock(vmServer, vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.ulLange);
        MemCopy(vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.vbSockaddr, addrResult->ai_addr, vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.ulLange);

        if(!stServer.stSockaddrIV4_1.vbSockaddr){ (((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_SERVER_1, vstProgServer[SRV_PROGSERVER].bit128Core_1));
          MemCopy(stServer.bit128Core_1, vstProgServer[SRV_PROGSERVER].bit128Core_1, BY_BIT128); }
        freeaddrinfo(addrResult);
      }
      else{ stServer.stSockaddrIV6_1.vbSockaddr = nullptr; stServer.stSockaddrIV6_1.ulLange = NULL;
            vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.vbSockaddr = nullptr; vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.ulLange = NULL; }
      addrResult = nullptr;
    }

	}
  stServer.asIPClient = asName;
  InitializeCriticalSection(&stServer.csServer);
  stServer.usPort = PORT_SERVER;
  stServer.bServer_2 = false;
  stServer.av16AES_CryptKeys = nullptr;

  vstProgServer[SRV_PROGSERVER].asIPClient = asName;
  InitializeCriticalSection(&vstProgServer[SRV_PROGSERVER].csServer);
  vstProgServer[SRV_PROGSERVER].usPort = PORT_SERVER;
  vstProgServer[SRV_PROGSERVER].bServer_2 = false;
  vstProgServer[SRV_PROGSERVER].av16AES_CryptKeys = nullptr;

	addrVorgabe.ai_family = AF_INET;
  if(!getaddrinfo(DNS_ADMINSERVER_1, PORT_ADMIN_STR, &addrVorgabe, &addrResult)){
    stAdminServer.stSockaddrIV4_1.ulLange = (ULONG)addrResult->ai_addrlen;
    stAdminServer.stSockaddrIV4_1.vbSockaddr = VMBlock(vmServer, stAdminServer.stSockaddrIV4_1.ulLange);
    MemCopy(stAdminServer.stSockaddrIV4_1.vbSockaddr, addrResult->ai_addr, stAdminServer.stSockaddrIV4_1.ulLange);

    ((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_ADMINSERVER_1, stAdminServer.bit128Core_1);
    freeaddrinfo(addrResult);
  }
  else{ stAdminServer.stSockaddrIV4_1.vbSockaddr = nullptr; stAdminServer.stSockaddrIV4_1.ulLange = NULL; }
  addrResult = nullptr;

	addrVorgabe.ai_family = AF_INET6;
	if(!getaddrinfo(DNS_ADMINSERVER_1, PORT_ADMIN_STR, &addrVorgabe, &addrResult)){
		stAdminServer.stSockaddrIV6_1.ulLange = (ULONG)addrResult->ai_addrlen;
		stAdminServer.stSockaddrIV6_1.vbSockaddr = VMBlock(vmServer, stAdminServer.stSockaddrIV6_1.ulLange);
		MemCopy(stAdminServer.stSockaddrIV6_1.vbSockaddr, addrResult->ai_addr, stAdminServer.stSockaddrIV6_1.ulLange);

    if(!stAdminServer.stSockaddrIV4_1.vbSockaddr) ((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_ADMINSERVER_1, stAdminServer.bit128Core_1);
		freeaddrinfo(addrResult);
	}
  else{ stAdminServer.stSockaddrIV6_1.vbSockaddr = nullptr; stAdminServer.stSockaddrIV6_1.ulLange = NULL; }
  addrResult = nullptr;

  addrVorgabe.ai_family = AF_INET;
  if(!getaddrinfo(DNS_ADMINSERVER_2, PORT_ADMIN_STR, &addrVorgabe, &addrResult)){
    stAdminServer.stSockaddrIV4_2.ulLange = (ULONG)addrResult->ai_addrlen;
    stAdminServer.stSockaddrIV4_2.vbSockaddr = VMBlock(vmServer, stAdminServer.stSockaddrIV4_2.ulLange);
    MemCopy(stAdminServer.stSockaddrIV4_2.vbSockaddr, addrResult->ai_addr, stAdminServer.stSockaddrIV4_2.ulLange);

    ((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_ADMINSERVER_2, stAdminServer.bit128Core_2);
    freeaddrinfo(addrResult);
  }
  else{ stAdminServer.stSockaddrIV4_2.vbSockaddr = nullptr; stAdminServer.stSockaddrIV4_2.ulLange = NULL; }
  addrResult = nullptr;

  addrVorgabe.ai_family = AF_INET6;
  if(!getaddrinfo(DNS_ADMINSERVER_2, PORT_ADMIN_STR, &addrVorgabe, &addrResult)){
    stAdminServer.stSockaddrIV6_2.ulLange = (ULONG)addrResult->ai_addrlen;
    stAdminServer.stSockaddrIV6_2.vbSockaddr = VMBlock(vmServer, stAdminServer.stSockaddrIV6_2.ulLange);
    MemCopy(stAdminServer.stSockaddrIV6_2.vbSockaddr, addrResult->ai_addr, stAdminServer.stSockaddrIV6_2.ulLange);

    if(!stAdminServer.stSockaddrIV4_2.vbSockaddr) ((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_ADMINSERVER_2, stAdminServer.bit128Core_2);
    freeaddrinfo(addrResult);
  }
  else{ stAdminServer.stSockaddrIV6_2.vbSockaddr = nullptr; stAdminServer.stSockaddrIV6_2.ulLange = NULL; }
  addrResult = nullptr;

	addrVorgabe.ai_family = AF_INET;
  if(!getaddrinfo(DNS_LOGINSERVER_1, PORT_LOGIN_STR, &addrVorgabe, &addrResult)){
    stLoginServer.stSockaddrIV4_1.ulLange = (ULONG)addrResult->ai_addrlen;
    stLoginServer.stSockaddrIV4_1.vbSockaddr = VMBlock(vmServer, stLoginServer.stSockaddrIV4_1.ulLange);
    MemCopy(stLoginServer.stSockaddrIV4_1.vbSockaddr, addrResult->ai_addr, stLoginServer.stSockaddrIV4_1.ulLange);

    ((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_LOGINSERVER_1, stLoginServer.bit128Core_2);
    freeaddrinfo(addrResult);
  }
  else{ stLoginServer.stSockaddrIV4_1.vbSockaddr = nullptr; stLoginServer.stSockaddrIV4_1.ulLange = NULL; }
  addrResult = nullptr;

	addrVorgabe.ai_family = AF_INET6;
	if(!getaddrinfo(DNS_LOGINSERVER_1, PORT_LOGIN_STR, &addrVorgabe, &addrResult)){
    stLoginServer.stSockaddrIV6_1.ulLange = (ULONG)addrResult->ai_addrlen;
    stLoginServer.stSockaddrIV6_1.vbSockaddr = VMBlock(vmServer, stLoginServer.stSockaddrIV6_1.ulLange);
		MemCopy(stLoginServer.stSockaddrIV6_1.vbSockaddr, addrResult->ai_addr, stLoginServer.stSockaddrIV6_1.ulLange);

    if(!stLoginServer.stSockaddrIV4_1.vbSockaddr) ((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_LOGINSERVER_1, stLoginServer.bit128Core_2);
		freeaddrinfo(addrResult);
	}
  else{ stLoginServer.stSockaddrIV6_1.vbSockaddr = nullptr; stLoginServer.stSockaddrIV6_1.ulLange = NULL; }
  addrResult = nullptr;

  addrVorgabe.ai_family = AF_INET;
  if(!getaddrinfo(DNS_LOGINSERVER_2, PORT_LOGIN_STR, &addrVorgabe, &addrResult)){
    stLoginServer.stSockaddrIV4_2.ulLange = (ULONG)addrResult->ai_addrlen;
    stLoginServer.stSockaddrIV4_2.vbSockaddr = VMBlock(vmServer, stLoginServer.stSockaddrIV4_2.ulLange);
    MemCopy(stLoginServer.stSockaddrIV4_2.vbSockaddr, addrResult->ai_addr, stLoginServer.stSockaddrIV4_2.ulLange);

    (((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_LOGINSERVER_2, stLoginServer.bit128Core_2));
    freeaddrinfo(addrResult);
  }
  else{ stLoginServer.stSockaddrIV4_2.vbSockaddr = nullptr; stLoginServer.stSockaddrIV4_2.ulLange = NULL; }
  addrResult = nullptr;

  addrVorgabe.ai_family = AF_INET6;
  if(!getaddrinfo(DNS_LOGINSERVER_2, PORT_LOGIN_STR, &addrVorgabe, &addrResult)){
    stLoginServer.stSockaddrIV6_2.ulLange = (ULONG)addrResult->ai_addrlen;
    stLoginServer.stSockaddrIV6_2.vbSockaddr = VMBlock(vmServer, stLoginServer.stSockaddrIV6_2.ulLange);
    MemCopy(stLoginServer.stSockaddrIV6_2.vbSockaddr, addrResult->ai_addr, stLoginServer.stSockaddrIV6_2.ulLange);

    if(!stLoginServer.stSockaddrIV4_2.vbSockaddr) (((FnDNSToCore*)vbProgInternA)[FN_DNSTOCORE](DNS_LOGINSERVER_2, stLoginServer.bit128Core_2));
    freeaddrinfo(addrResult);
  }
  else{ stLoginServer.stSockaddrIV6_2.vbSockaddr = nullptr; stLoginServer.stSockaddrIV6_2.ulLange = NULL; }
  addrResult = nullptr;

  stAdminServer.asIPClient = asName;
  InitializeCriticalSection(&stAdminServer.csServer);
  stAdminServer.usPort = PORT_ADMIN;
  stAdminServer.bServer_2 = false;
  stAdminServer.av16AES_CryptKeys = nullptr;

  stLoginServer.asIPClient = asName;
  InitializeCriticalSection(&stLoginServer.csServer);
  stLoginServer.usPort = PORT_LOGIN;
  stLoginServer.bServer_2 = false;
  stLoginServer.av16AES_CryptKeys = nullptr;

  STTHDBStart* thstDBStart;
  thstDBStart = (STTHDBStart*)VMBlock(sizeof(STTHDBStart));
  thstDBStart->bInit = bInit;
  thstDBStart->hThread = CreateThread(NULL, 0, thDBStart, thstDBStart, CREATE_SUSPENDED, NULL);
  SetThreadPriority(thstDBStart->hThread, THREAD_PRIORITY_NORMAL);
  ResumeThread(thstDBStart->hThread);

  thstSitzGultig = (STTHSitzGultig*)VMBlock(vmServer, sizeof(STTHSitzGultig));
  thstSitzGultig->bEnde = false;
  thstSitzGultig->hThread = CreateThread(NULL, 0, thServerSitzGultig, thstSitzGultig, CREATE_SUSPENDED, NULL);
  SetThreadPriority(thstSitzGultig->hThread, THREAD_PRIORITY_IDLE);

  CreateTimerQueueTimer(&htSitzungGultig, hTimerQueue, (WAITORTIMERCALLBACK)Timer_SitzungGultig, NULL, 1000, 30000, 0);

  SetEvent(phthDBTabellen[ucTabAnzahl]);

  return true;
}
//-------------------------------------------------------------------------------------------------------------------------------------------
VMEMORY __vectorcall COServer::COFreiV(void)
{
  LogEintrag_Server(pBasisServer->asName, "Der Server wurde beendet");

  thstSitzGultig->bEnde = true; ResumeThread(thstSitzGultig->hThread);
  CloseHandle(thstSitzGultig->hThread); VMFrei(vmServer, thstSitzGultig);

  DeleteCriticalSection(&stCoreServer.csServer); VMFrei(vmServer, stCoreServer.stSockaddrIV6_1.vbSockaddr);
  DeleteCriticalSection(&stServer.csServer); DeleteCriticalSection(&stAdminServer.csServer);
  DeleteCriticalSection(&stLoginServer.csServer); DeleteCriticalSection(&vstProgServer[SRV_PROGSERVER].csServer);

  VMFrei(vmServer, stServer.stSockaddrIV6_1.vbSockaddr); VMFrei(vmServer, stLoginServer.stSockaddrIV6_1.vbSockaddr);
  VMFrei(vmServer, stServer.stSockaddrIV6_2.vbSockaddr); VMFrei(vmServer, stLoginServer.stSockaddrIV6_2.vbSockaddr);

  VMFrei(vmServer, stAdminServer.stSockaddrIV6_1.vbSockaddr); VMFrei(vmServer, stAdminServer.stSockaddrIV6_2.vbSockaddr);
  VMFrei(vmServer, vstProgServer[SRV_PROGSERVER].stSockaddrIV6_1.vbSockaddr); VMFrei(vmServer, vstProgServer[SRV_PROGSERVER].stSockaddrIV6_2.vbSockaddr);
  VMFrei(vmServer, vstProgServer);

  return ((COBasisServer*)this)->COFreiV();
}
//-------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COServer::DBTabelleLesen(COProtokollServer* pRePagServer)
{
  if(pRePagServer->Empfangen()){
    BYTE ucTabelle;
    pRePagServer->Lese(&ucTabelle, BY_BYTE);
    switch(ucTabelle){
      case TAB_TEST: pRePagServer->NeueSendung(); TabTest(pRePagServer); break;




     
    }
  }
  pRePagServer->Senden();
}
//-------------------------------------------------------------------------------------------------------------------------------------------
/******************************************************************************
MIT License

Copyright(c) 2025 René Pagel

Filename: OBank.cpp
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
//------------------------------------------------------------------------------------------------------------------------------------------
void __vectorcall COServer::TabTest(COProtokollServer* pRePagServer)
{
	BYTE ucTemp = TAB_TEST; pRePagServer->Schreibe(&ucTemp, BY_BYTE);
	BYTE ucSpalten = TabSpaltenAnzahl(TAB_TEST); pRePagServer->Schreibe(&ucSpalten, BY_BYTE);
	ucTemp = 0; pRePagServer->Schreibe(&ucTemp, BY_BYTE);
	pRePagServer->Schreibe(TabStatusSpalten(TAB_TEST), TabSpaltenAnzahl(TAB_TEST));
	for(ucTemp = 0; ucTemp < ucSpalten; ucTemp++) pRePagServer->Schreibe(&ucTemp, BY_BYTE);

	void* pvDatenSatz = ErsterDatenSatz(TAB_TEST);
	while(pvDatenSatz){
		FeldWert(TAB_BENUTZER, pvDatenSatz, SPL_TEST_ULTEST, pRePagServer);
		FeldWert(TAB_BENUTZER, pvDatenSatz, SPL_TEST_SSTEST, pRePagServer);
		FeldWert(TAB_BENUTZER, pvDatenSatz, SPL_TEST_ZTEST, pRePagServer);
		FeldWert(TAB_BENUTZER, pvDatenSatz, SPL_TEST_K4TEST, pRePagServer);
		NachsterDatenSatz(TAB_BENUTZER, pvDatenSatz);
	}
	DatenSatzEnde(TAB_BENUTZER);
	if(pRePagServer->ucInfo) FehlerEintrag(pBasisServer->asName, "Fehler bei TabTest", pRePagServer->ucInfo);
}
//-------------------------------------------------------------------------------------------------------------------------------------------
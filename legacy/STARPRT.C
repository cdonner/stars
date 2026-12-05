/***************************************************************************

Here are two other versions of the StarPrint function:

    - the first one uses metafile storing,
    - the other one uses metafile and banding, but was actually not
      working, so the function used in the program which sends printer
      output directly to the spooler turned out best.

    chdo.

 ***************************************************************************/
int StarPrint(hWnd)                       /* Meta-file version          */
{
HDC hPr;                                  /* handle to printer device */
short xPage,yPage;
char  temp[127];                          /* Temp filename buffer */
HDC hMFDC;                                /* handle to metafile DC    */
RECT Rect;                                /* Banding  rect       */


   if(!GetCurrentPrinter())
   {
     OKMessBox(hWnd, IDS_NOPRINTER, (PSTR)NULL);
     return (NULL);
   }

   hPr = CreateDC((LPSTR)pPrintDriver, (LPSTR)pPrintType,
                  (LPSTR)pPrintPort,   (LPSTR) NULL);
   if (!hPr)
   {
     OKMessBox(hWnd, IDS_NOPRINT, (PSTR)NULL);
     return (NULL);
   }

   lpAbortDlg =  MakeProcInstance(AbortDlg, hInst);
   lpAbortProc = MakeProcInstance(AbortProc, hInst);

   xPage = GetDeviceCaps(hPr,HORZRES);
   yPage = GetDeviceCaps(hPr,VERTRES);
   GetLogPoints(hPr,xPage,yPage);

   Escape(hPr, SETABORTPROC, NULL,
       (LPSTR) (long) lpAbortProc,
       (LPSTR) NULL);

   if (Escape(hPr, STARTDOC, 5, (LPSTR)AppName,(LPSTR)NULL)<=0)
   {
       OKMessBox(hWnd, IDS_NOPRINT, (PSTR)NULL);
       FreeProcInstance(AbortDlg);
       FreeProcInstance(AbortProc);
       DeleteDC(hPr);
       return(NULL);
   }

   bAbort = FALSE;
   hAbortDlgWnd = CreateDialog(hInst, "AbortDlg", hWnd, lpAbortDlg);
   EnableWindow(hWnd, FALSE);

   SetMapMode(hPr,MM_ISOTROPIC);
   SetWindowExt(hPr,dtor(himaus*1.2)*2*STRETCH,
                    dtor(himaus*1.2)*2*STRETCH);
   SetViewportExt(hPr,xPage,yPage);
   SetViewportOrg(hPr,xPage/2,yPage/2);

   GetTempFileName(0,(LPSTR)AppName,0,(LPSTR)temp);

   if((hMFDC = CreateMetaFile((LPSTR)temp)) == NULL)
   {
     OKMessBox(hWnd, IDS_META,(PSTR)temp);
   }
   else
   {
     starpaint(hWnd,hMFDC,PRINTER);
     hMetaFileP = CloseMetaFile(hMFDC);

     if(!bAbort)
     {

       SelectObject(hPr,hBlackPen);
       SelectObject(hPr,hBlackBrush);

       PlayMetaFile(hPr,hMetaFileP);
       NonMetaPaint(hWnd,hPr);

       Escape(hPr,NEWFRAME,NULL,(LPSTR)NULL,(LPSTR)NULL);

     }
     DeleteMetaFile(hMetaFileP);
     unlink(temp);
   }

   Escape(hPr,ENDDOC,NULL,(LPSTR)NULL,(LPSTR)NULL);

   EnableWindow(hWnd, TRUE);

   DestroyWindow(hAbortDlgWnd);
   FreeProcInstance(AbortDlg);
   FreeProcInstance(AbortProc);
   DeleteDC(hPr);
   return(NULL);
}



/***************************************************************************/
int StarPrint(hWnd)                       /* Banding version, not working !? */
{
HDC hPr;                                  /* handle to printer device */
short xPage,yPage;
char  temp[127];                          /* Temp filename buffer */
HDC hMFDC;                                /* handle to metafile DC    */
RECT Rect;                                /* Banding  rect       */


   if(!GetCurrentPrinter())
   {
     OKMessBox(hWnd, IDS_NOPRINTER, (PSTR)NULL);
     return (NULL);
   }

   hPr = CreateDC((LPSTR)pPrintDriver, (LPSTR)pPrintType,
                  (LPSTR)pPrintPort,   (LPSTR) NULL);
   if (!hPr)
   {
     OKMessBox(hWnd, IDS_NOPRINT, (PSTR)NULL);
     return (NULL);
   }

   lpAbortDlg =  MakeProcInstance(AbortDlg, hInst);
   lpAbortProc = MakeProcInstance(AbortProc, hInst);

   xPage = GetDeviceCaps(hPr,HORZRES);
   yPage = GetDeviceCaps(hPr,VERTRES);
   GetLogPoints(hPr,xPage,yPage);

   Escape(hPr, SETABORTPROC, NULL,
       (LPSTR) (long) lpAbortProc,
       (LPSTR) NULL);

   if (Escape(hPr, STARTDOC, 5, (LPSTR)AppName,(LPSTR)NULL)<=0)
   {
       OKMessBox(hWnd, IDS_NOPRINT, (PSTR)NULL);
       FreeProcInstance(AbortDlg);
       FreeProcInstance(AbortProc);
       DeleteDC(hPr);
       return(NULL);
   }

   bAbort = FALSE;
   hAbortDlgWnd = CreateDialog(hInst, "AbortDlg", hWnd, lpAbortDlg);
   EnableWindow(hWnd, FALSE);

   SetMapMode(hPr,MM_ISOTROPIC);
   SetWindowExt(hPr,dtor(himaus*1.2)*2*STRETCH,
                    dtor(himaus*1.2)*2*STRETCH);
   SetViewportExt(hPr,xPage,yPage);
   SetViewportOrg(hPr,xPage/2,yPage/2);

   GetTempFileName(0,(LPSTR)AppName,0,(LPSTR)temp);

   if((hMFDC = CreateMetaFile((LPSTR)temp)) == NULL)
   {
     OKMessBox(hWnd, IDS_META,(PSTR)temp);
   }
   else
   {
     starpaint(hWnd,hMFDC,PRINTER);
     hMetaFileP = CloseMetaFile(hMFDC);

     if(!bAbort)
     {
       if(Escape(hPr,NEXTBAND,0,NULL,(LPSTR)&Rect) > 0)
       {
         while(!IsRectEmpty(&Rect))
         {
           SelectObject(hPr,hBlackPen);
           SelectObject(hPr,hBlackBrush);

           PlayMetaFile(hPr,hMetaFileP);
           NonMetaPaint(hWnd,hPr);

           if(Escape(hPr,NEXTBAND,0,NULL,(LPSTR)&Rect)<0)
           {
             OKMessBox(hWnd, IDS_NBAND,(PSTR)NULL);
             break;
           }
         }
         Escape(hPr,NEWFRAME,NULL,(LPSTR)NULL,(LPSTR)NULL);
       }
       else
         OKMessBox(hWnd, IDS_BAND,(PSTR)NULL);
     }
     DeleteMetaFile(hMetaFileP);
     unlink(temp);
   }

   Escape(hPr,ENDDOC,NULL,(LPSTR)NULL,(LPSTR)NULL);

   EnableWindow(hWnd, TRUE);

   DestroyWindow(hAbortDlgWnd);
   FreeProcInstance(AbortDlg);
   FreeProcInstance(AbortProc);
   DeleteDC(hPr);
   return(NULL);
}


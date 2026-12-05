/****************************************************************************

    PROGRAM: stars.c

    DATE:    24.2.1990,  June 92

    (C) 1990,92 Christian Donner VIE

****************************************************************************/

#include <stdlib.h>
#include <math.h>
#include <io.h>
#include <sys\types.h>
#include <sys\stat.h>
#include <dos.h>
#include <time.h>
#include <string.h>
#include <limits.h>
#undef NULL
#include <windows.h>
#include "stars.h"

HANDLE hInst;                       /* current instance    */
HANDLE hStarbuf;                    /* star data table     */
HANDLE hObjbuf;
HANDLE hConstelbuf;
HANDLE hMetaFileS;                  /* screen  MetaFile handle     */
HANDLE hMetaFileC;                  /* clip    MetaFile handle     */

HANDLE hXCo;                        /* X coords table */
HANDLE hYCo;                        /* Y coords table */
HANDLE hDBIX;                       /* star Databse index */
unsigned StarsOnScreen=0;

HMENU  hSmenu;
HMENU  hSdisabled;

HWND   hSDlg = NULL;
HWND   hKDlg = NULL;
BOOL   bQuery = FALSE;
BOOL   bKont  = FALSE;
BOOL   bText  = TRUE;

HBRUSH hWhiteBrush;
HBRUSH hBlackBrush;
HBRUSH hEmptyBrush;

HPEN   hWhitePen;
HPEN   hBlackPen;
HPEN   hRedDotPen;
HPEN   hBlueDotPen;

HFONT  hFont;

HDC qhDC;                               /* handle to screen device context */

BOOL   bAbort;                          /* Abort stuff                */
HWND   hAbortDlgWnd;
FARPROC lpAbortDlg, lpAbortProc;

char   PrintInfo[80];                   /* Printer driver information */
PSTR   pPrintType;                      /* used by GetProfileString() */
PSTR   pPrintDriver;
PSTR   pPrintPort;

BOOL   bDidmeta = FALSE;

WORD   wLogPoints;                      /* number of log. points for  */
                                        /* one device point (diamet!) */

WORD   wMode    = IDM_STAR;             /* draw what ? */
BOOL   bHorizon = TRUE;
BOOL   bNswo    = TRUE;
BOOL   bEclip   = FALSE;
BOOL   bEquat   = FALSE;

char   tempfil[127];                    /* Temp filename buffer */

OFSTRUCT OfStruct;
OFSTRUCT dbfStruct;
struct stat F1Stat;                     /* information from fstat() */
struct stat F2Stat;
struct stat F3Stat;
struct stat FFStat;

char StarFile[] = "STARS.BIN";          /* Data file names */
char ObjFile[]  = "OBJECTS.BIN";
char ConsFile[] = "CONTOUR.BIN";
char DbfFile[]  = "DBF.BIN";
char AppName[]  = "Stars";
char str[255];

struct star
{
   char name[20];
   char bez[15];
   char sternbild[20];
};
typedef struct star STAR;

int  ix = -1, oldix = -1;
int  iy = -1, oldiy = -1;

double  grenz    = 4.;                  /* parameters */
double  himaus   = 90;
int     magmas   = 8;
int     minmas   = 4;
double  geob     = 48;
double  geol     = -16;
double  geolzone = -15;

int     std,min,sec,tag,mon,jar;
unsigned starcnt,objcnt,constelcnt;

double eclip [ECLIPTICPOINTS][2];      /* Ecliptic coords */

WORD lin[MAXTOP][3];
WORD lintop=0;

/* Additional variables **********************************************/

unsigned dayssince1900;                 /* Days since 01.01.1900 */
double   greenwichsidtime;              /* Greenwich siderial time at 0h00 */
double   hgeol, hgeolzone;              /* longitude (hours) */
double   rgeob;                         /* latitude (rad) */
double   htime;                         /* local time (hours) */
double   rsidtime;                      /* local siderial time (rad) */
double   sector;                        /* sector of cel. globe (cos) */
double   sinlat,coslat;                 /* sin,cos of latitude */

/* Floating point helpers **************************************************/

double rtod(double rad)                 /* rad to degree conversion */
{ return(rad*180/PI); }

double dtor(double deg)                 /* degree to rad conversion */
{ return(deg/180*PI); }

double round(double x)                  /* round off floating point */
{ return(((x-floor(x))<0.5)?floor(x):ceil(x)); }

/***************************************************************************/

void CalcEcliptic()
{
int i, j;
  j = 360/ECLIPTICPOINTS;
  for (i=0; i<ECLIPTICPOINTS; i++)
  {
    eclip[i][0] =  dtor(j*i);                        // rectasc.
    eclip[i][1] =  dtor(sin(dtor(j*i))*23.5);        // decl.
  }
}

/***************************************************************************/
/* function reads files and moves data to the global heap.
   This is necessary since read() takes a near pointer ! */

unsigned loadfile(hWnd,name,hand,FStat)
HWND hWnd;
char *name;
HANDLE *hand;
struct stat *FStat;
{
int hFile;
unsigned IOStatus=1;
LPSTR buf,buf1;
char rdbuf[512];
unsigned i=0;

  if ((hFile = OpenFile(name, (LPOFSTRUCT) &OfStruct, OF_READ)) < 0)
  {
    OKMessBox(hWnd, IDS_FILENOTFOUND, name);
    return (NULL);
  }
  else
    fstat(hFile, FStat);

  if((*hand = GlobalAlloc(GMEM_MOVEABLE,FStat->st_size+1)) == NULL)
  {
    OKMessBox(hWnd, IDS_ALLOC, (PSTR)NULL);
    close(hFile);
    return (NULL);
  }
  buf = GlobalLock(*hand);

  buf1 = (LPSTR)rdbuf;
  while(IOStatus)
  {
    IOStatus = read(hFile,rdbuf,512);
    movedata(FP_SEG(buf1),FP_OFF(buf1),
             FP_SEG(buf),i+FP_OFF(buf),IOStatus);
    i+=IOStatus;
  }
  GlobalUnlock(*hand);
  close(hFile);

  if (i != FStat->st_size)
  {
    OKMessBox(hWnd, IDS_READ, name);
    return(NULL);
  }
  return(i);
}


/***************************************************************************/

int PASCAL WinMain(hInstance, hPrevInstance, lpCmdLine, nCmdShow)
HANDLE hInstance;                            /* current instance             */
HANDLE hPrevInstance;                        /* previous instance            */
LPSTR lpCmdLine;                             /* command line                 */
int nCmdShow;                                /* show-window type (open/icon) */
{
HWND hWnd;                                   /* window handle                */
MSG msg;                                     /* message                      */


    if (!hPrevInstance)                 /* Has application been initialized? */
        if (!starsInit(hInstance))
            return (NULL);              /* Exits if unable to initialize     */

    hInst = hInstance;                  /* Saves the current instance        */


    hWnd = CreateWindow(AppName,                  /* window class            */
        AppName,                                  /* window name             */
        WS_OVERLAPPEDWINDOW,                      /* window style            */
        CW_USEDEFAULT,                            /* x position              */
        CW_USEDEFAULT,                            /* y position              */
        CW_USEDEFAULT,                            /* width                   */
        CW_USEDEFAULT,                            /* height                  */
        NULL,                                     /* parent handle           */
        NULL,                                     /* menu or child ID        */
        hInstance,                                /* instance                */
        NULL);                                    /* additional info         */

    if (!hWnd)                                    /* Was the window created? */
        return (FALSE);

    starcnt    = loadfile(hWnd,StarFile,&hStarbuf   ,&F1Stat)/STARRECLEN;
    objcnt     = loadfile(hWnd,ObjFile ,&hObjbuf    ,&F2Stat)/STARRECLEN;
    constelcnt = loadfile(hWnd,ConsFile,&hConstelbuf,&F3Stat)/CONTOURRECLEN;
    OpenFile (DbfFile, (LPOFSTRUCT) &dbfStruct, OF_EXIST);

    if(!starcnt | !objcnt | !constelcnt)          /* no empty files allowed  */
    {
      OKMessBox(hWnd,IDS_FATAL,(PSTR)NULL);
      return(NULL);
    }

    hXCo  = GlobalAlloc (GMEM_MOVEABLE, starcnt * 2);
    hYCo  = GlobalAlloc (GMEM_MOVEABLE, starcnt * 2);
    hDBIX = GlobalAlloc (GMEM_MOVEABLE, starcnt * 2);

    if(!hXCo | !hYCo | !hDBIX)          /* alloc error  */
    {
      OKMessBox (hWnd,IDS_ALLOC, (PSTR)NULL);
      return(NULL);
    }

    CalcEcliptic();

    CurrentTime();
    filladdvars();                                /* calcs add. variables    */
    ShowWindow(hWnd, nCmdShow);                   /* Shows the window        */
    UpdateWindow(hWnd);                           /* Sends WM_PAINT message  */

    while (GetMessage(&msg,        /* message structure                      */
            NULL,                  /* handle of window receiving the message */
            NULL,                  /* lowest message to examine              */
            NULL))                 /* highest message to examine             */
    {
      if ((!hSDlg || !IsDialogMessage (hSDlg, &msg)) &&
          (!hKDlg || !IsDialogMessage (hKDlg, &msg))   )
      {
        TranslateMessage(&msg);    /* Translates virtual key codes           */
        DispatchMessage(&msg);     /* Dispatches message to window           */
      }
    }
    GlobalFree(hStarbuf);

    GlobalFree(hXCo);
    GlobalFree(hYCo);
    GlobalFree(hDBIX);

    GlobalFree(hObjbuf);
    GlobalFree(hConstelbuf);
    return (msg.wParam);           /* Returns the value from PostQuitMessage */
}

/***************************************************************************/
void filladdvars()
{
int incs=0;

  if(mon<3) incs=mon;                   /* Days since 1901.01.01 */
  if(jar%4) incs++;
  dayssince1900 = (unsigned)(jar*365.25-round((13-mon)*30.6)+tag+incs);

                                        /* Siderial time 0 UT Greenwich */
  greenwichsidtime = 24 * fmod(1.002737909 * dayssince1900 + 0.274907,1.);

  hgeol = geol*24/360;                  /* longitude (h) */
  hgeolzone = geolzone*24/360;

  rgeob = dtor(geob);                   /* latitude (rad) */

  htime = ((double)sec/60+(double)min)/60+std;       /* local time (h) */

                                        /* local siderial time (rad) */
  rsidtime = ((htime+hgeolzone)/0.997269566+greenwichsidtime-hgeol)*2*PI/24;

  sector = cos(dtor(himaus*1.2));       /* peek behind bHorizon (20%) */

  sinlat = sin(rgeob);                  /* calculate these only once ! */
  coslat = cos(rgeob);
}

/***************************************************************************/
BOOL ParamOK(hWnd)
HWND hWnd;
{
int IDString=0,IDFocus;

  if(himaus<0 || himaus>180)
  {
    IDString = IDS_ESECTOR;
    IDFocus  = ID_HIMAUS;
  }
  if(magmas<1 || magmas>50)
  {
    IDString = IDS_EMAGMAS;
    IDFocus  = ID_MAGNI;
  }
  if(minmas<1 || minmas>50)
  {
    IDString = IDS_EMINMAS;
    IDFocus  = ID_MAGNIMIN;
  }
  if(geob<-90 || geob>90)
  {
    IDString = IDS_ELAT;
    IDFocus  = ID_BREITE;
  }
  if(geol<-180 || geol>360)
  {
    IDString = IDS_ELON;
    IDFocus  = ID_LAENGE;
  }
  else if(tag<1 || tag>31 || mon<1 || mon>12 || jar<01 || jar>99)
  {
    IDString = IDS_EDATE;
    IDFocus  = ID_DAY;
  }
  else if(std>24 || min>60 || sec>60)
  {
    IDString = IDS_ETIME;
    IDFocus  = ID_HOUR;
  }
  else if(geolzone<-180 || geolzone>360)
  {
    IDString = IDS_ELONZ;
    IDFocus  = ID_LAENGEZONE;
  }

  if(IDString)
  {
    OKMessBox(hWnd,IDString,(PSTR)NULL);
    SetFocus(GetDlgItem(hWnd, IDFocus));
    return(FALSE);
  }
  return(TRUE);
}


/***************************************************************************/
/* function makes a REAL! string using results of fcvt() */
void fillstr(pNew,pOld,wDec,wSign)
PSTR pNew,pOld;
WORD wDec,wSign;
{
int i=0,j=0;

  while(*(pOld+i))
  {
    if(!i)
    {
      if(wSign)
      {
        *(pNew)='-';
        j++;
      }
    }
    if(i==wDec)
    {
      *(pNew+j)='.';
      j++;
    }
    *(pNew+j) = *(pOld+i);
    j++;
    i++;
  }
  *(pNew+j)='\0';
}


/***************************************************************************/



BOOL starsInit(hInstance)
HANDLE hInstance;                              /* current instance           */
{
WNDCLASS WC;                                   /* structure                  */

    WC.style = CS_HREDRAW | CS_VREDRAW | CS_BYTEALIGNCLIENT;
    WC.lpfnWndProc = starsWndProc;
    WC.hInstance = hInstance;
    WC.hIcon = LoadIcon(hInstance,AppName);
    WC.hCursor = LoadCursor(NULL, IDC_ARROW);
    WC.hbrBackground = GetStockObject(BLACK_BRUSH);
    WC.lpszMenuName = (LPSTR) "smenu";
    WC.lpszClassName = (LPSTR) AppName;

    return(RegisterClass(&WC));
}

/***************************************************************************/

BOOL FAR PASCAL ParamDlg(hDlg, message, wParam, lParam)
HWND hDlg;
unsigned message;
WORD wParam;
LONG lParam;
{
BOOL bTL;
char lgrenz[10],lhi[10],lmagni[10],lbreite[10],llaenge[10],lzone[10];
char *strng;
int dec=0,sgn=0;

    switch (message) {
        case WM_COMMAND:
            switch (wParam) {

                case IDOK:

                    GetDlgItemText(hDlg, ID_GRENZ, lgrenz, 10);
                    GetDlgItemText(hDlg, ID_HIMAUS, lhi, 10);
                    GetDlgItemText(hDlg, ID_BREITE, lbreite, 10);
                    GetDlgItemText(hDlg, ID_LAENGE, llaenge, 10);
                    GetDlgItemText(hDlg, ID_LAENGEZONE, lzone, 10);

                    magmas = GetDlgItemInt(hDlg, ID_MAGNI,(BOOL FAR *)
                                                            &bTL,FALSE);
                    minmas = GetDlgItemInt(hDlg, ID_MAGNIMIN,(BOOL FAR *)
                                                            &bTL,FALSE);
                    tag = GetDlgItemInt(hDlg, ID_DAY  ,(BOOL FAR *)&bTL,FALSE);
                    mon = GetDlgItemInt(hDlg, ID_MONTH,(BOOL FAR *)&bTL,FALSE);
                    jar = GetDlgItemInt(hDlg, ID_YEAR ,(BOOL FAR *)&bTL,FALSE);
                    std = GetDlgItemInt(hDlg, ID_HOUR ,(BOOL FAR *)&bTL,FALSE);
                    min = GetDlgItemInt(hDlg, ID_MIN  ,(BOOL FAR *)&bTL,FALSE);
                    sec = GetDlgItemInt(hDlg, ID_SEC  ,(BOOL FAR *)&bTL,FALSE);

                    grenz  = atof(lgrenz);
                    himaus = atof(lhi);
                    geob   = atof(lbreite);
                    geol   = atof(llaenge);
                    geolzone = atof(lzone);

                    if(ParamOK(hDlg))
                    {
                      filladdvars();
                      EndDialog(hDlg, IDOK);
                      return(TRUE);
                    }
                    break;

                case IDCANCEL:

                    EndDialog(hDlg, IDCANCEL);
                    return(TRUE);
            }
            break;

        case WM_INITDIALOG:                        /* Request to initalize   */
            strng = fcvt(grenz,5,&dec,&sgn);
            fillstr(lgrenz,strng,dec,sgn);

            strng = fcvt(himaus,5,&dec,&sgn);
            fillstr(lhi,strng,dec,sgn);

            strng = fcvt(geob,5,&dec,&sgn);
            fillstr(lbreite,strng,dec,sgn);

            strng = fcvt(geol,5,&dec,&sgn);
            fillstr(llaenge,strng,dec,sgn);

            strng = fcvt(geolzone,5,&dec,&sgn);
            fillstr(lzone,strng,dec,sgn);

            SetDlgItemText(hDlg, ID_GRENZ, lgrenz);
            SetDlgItemText(hDlg, ID_HIMAUS, lhi);
            SetDlgItemText(hDlg, ID_BREITE, lbreite);
            SetDlgItemText(hDlg, ID_LAENGE, llaenge);
            SetDlgItemText(hDlg, ID_LAENGEZONE, lzone);

            SetDlgItemInt (hDlg, ID_MAGNI, magmas, FALSE);
            SetDlgItemInt (hDlg, ID_MAGNIMIN, minmas, FALSE);
            SetDlgItemInt (hDlg, ID_DAY,   tag, FALSE);
            SetDlgItemInt (hDlg, ID_MONTH, mon, FALSE);
            SetDlgItemInt (hDlg, ID_YEAR,  jar, FALSE);
            SetDlgItemInt (hDlg, ID_HOUR,  std, FALSE);
            SetDlgItemInt (hDlg, ID_MIN ,  min, FALSE);
            SetDlgItemInt (hDlg, ID_SEC ,  sec, FALSE);

            SendDlgItemMessage(hDlg,               /* dialog handle          */
                ID_GRENZ,                          /* where to send message  */
                EM_SETSEL,                         /* select characters      */
                NULL,                              /* additional information */
                MAKELONG(0, 0x7fff));              /* Accept entire contents */

            SetFocus(GetDlgItem(hDlg, ID_GRENZ));
            return (FALSE);
    }
    return FALSE;
}

/***************************************************************************/
BOOL FAR PASCAL DataDlg(hDlg, message, wParam, lParam)
HWND hDlg;
unsigned message;
WORD wParam;
LONG lParam;
{
LPWORD lpIX;
LPSTR lpBuf;
unsigned i;
double rec,mag,dec;
char str[127];
int ifile;
STAR thestar;

    switch (message) {
        case WM_COMMAND:
            switch (wParam)
            {
                case ID_REREAD:
                    lpIX  = (LPWORD) GlobalLock (hDBIX);
                    lpBuf = GlobalLock (hStarbuf);
                    i = lpIX[ix];

                    ifile = OpenFile (DbfFile, &dbfStruct, OF_REOPEN);
                    lseek (ifile, (long)(i/STARRECLEN) * (long)sizeof(STAR), 0);
                    read (ifile, &thestar, sizeof(STAR));
                    close (ifile);


                    mag = (double)(*(lpBuf+i+4)&63)*MAGNEH - 1.5;
                    sprintf(str, "%3.4f", mag);
                    SetDlgItemText(hDlg, ID_MAG, str);

                    rec = rtod((double)(*(unsigned int far *)(lpBuf+i))*DECLEH) ;
                    sprintf(str, "%3.4f h", rec*24/360);
                    SetDlgItemText(hDlg, ID_RECT, str);

                    dec = -90+rtod((double)(*(unsigned int far *)(lpBuf+i+2))*DECLEH);
                    sprintf(str, "%3.4f deg", dec);
                    SetDlgItemText(hDlg, ID_DEC, str);

                    SetDlgItemText(hDlg, ID_NAME, thestar.name);
                    SetDlgItemText(hDlg, ID_BEZ, thestar.bez);
                    SetDlgItemText(hDlg, ID_BILD, thestar.sternbild);

                    SetDlgItemInt (hDlg, ID_IX , i/STARRECLEN, FALSE);

                    GlobalUnlock (hDBIX);
                    GlobalUnlock (hStarbuf);

                    EnableWindow(GetDlgItem (hDlg, ID_SAVE), TRUE);
                    break;

                case ID_SAVE:
                    GetDlgItemText(hDlg, ID_NAME, thestar.name, 19);
                    GetDlgItemText(hDlg, ID_BEZ,  thestar.bez, 14);
                    GetDlgItemText(hDlg, ID_BILD, thestar.sternbild, 19);

                    lpIX  = (LPWORD) GlobalLock (hDBIX);
                    lpBuf = GlobalLock (hStarbuf);
                    i = lpIX[ix];

                    ifile = OpenFile (DbfFile, &dbfStruct, OF_REOPEN | OF_WRITE);
                    lseek (ifile, (long)(i/STARRECLEN) * (long)sizeof(STAR), 0);
                    write (ifile, &thestar, sizeof(STAR));
                    close (ifile);
                    break;

                case IDOK:
                    DestroyWindow(hDlg);
                    hSDlg = NULL;
                    ix = oldix = -1;
                    return (TRUE);
                    break;
            }
            break;

        case WM_CLOSE:
            PostMessage (GetParent (hDlg), WM_COMMAND, IDM_QUERY, 0L);
            break;
        case WM_INITDIALOG:                        /* Request to initalize   */
            EnableWindow(GetDlgItem (hDlg, ID_SAVE), FALSE);
            return (FALSE);
    }
    return FALSE;
}

/***************************************************************************/
BOOL FAR PASCAL LoadDlg(hDlg, message, wParam, lParam)
HWND hDlg;                                /* window handle of the dialog box */
unsigned message;                         /* type of message                 */
WORD wParam;                              /* message-specific information    */
LONG lParam;
{
static char strFilename[127];             /* selection string buffer         */
static int  wIndex;                       /* combo selection index           */
int ifil;
LPWORD lpKo;


    switch (message) {
        case WM_INITDIALOG:                /* message: initialize dialog box */

            DlgDirListComboBox(hDlg,
                               (LPSTR) "*.kbi",         /* show files */
                               ID_COMBO,                /* in combobox */
                               NULL,
                               0);                      /* no directories */

            SetFocus(GetDlgItem(hDlg, ID_COMBO));
            break;

        case WM_COMMAND:                      /* message: received a command */
          switch (wParam)
          {
            case IDCANCEL:
                  EndDialog(hDlg, TRUE);
                  return (TRUE);
                  break;

            case IDOK:
                wIndex = (WORD) SendMessage (GetDlgItem(hDlg, ID_COMBO),
                                          CB_GETCURSEL, 0, 0L);
                if (wIndex == CB_ERR)
                    OkMessBox(hDlg, IDS_NOSELECTION, NULL,
                                     MB_ICONEXCLAMATION);
                else
                {
                    SendMessage (GetDlgItem(hDlg, ID_COMBO),
                                 CB_GETLBTEXT,
                                 wIndex,
                                 (LONG)(LPSTR)strFilename);

                    GlobalFree (hConstelbuf);
                    constelcnt = loadfile(hDlg,strFilename,
                                      &hConstelbuf,&FFStat)/CONTOURRECLEN;

                    lpKo  = (LPWORD) GlobalLock (hConstelbuf);
                    ifil = OpenFile("contour.bin", (LPOFSTRUCT) &OfStruct,
                                      OF_WRITE | OF_CREATE);
                    _lwrite (ifil, (LPSTR)lpKo, constelcnt*CONTOURRECLEN);
                    close (ifil);
                    GlobalUnlock (hConstelbuf);

                    EndDialog(hDlg, TRUE);
                    return (TRUE);
                }
                break;
          }
          break;
        default:
          return (FALSE);                     /* Didn't process a message    */
          break;
    }
    return (FALSE);
}

/***************************************************************************/
BOOL FAR PASCAL SaveDlg(hDlg, message, wParam, lParam)
HWND hDlg;                                /* window handle of the dialog box */
unsigned message;                         /* type of message                 */
WORD wParam;                              /* message-specific information    */
LONG lParam;
{
static char strFilename[27];             /* selection string buffer         */
char strmess[127];
int ifil;
LPWORD lpKo;
OFSTRUCT OfS;


    switch (message) {
        case WM_INITDIALOG:                /* message: initialize dialog box */
            SetFocus(GetDlgItem(hDlg, ID_KEDIT));
            break;

        case WM_COMMAND:                      /* message: received a command */
          switch (wParam)
          {
            case IDCANCEL:
                  EndDialog(hDlg, TRUE);
                  return (TRUE);
                  break;

            case IDOK:
                GetDlgItemText(hDlg, ID_KEDIT, strFilename, 126);
                if (strlen(strFilename) > 8)
                    OkMessBox(hDlg, IDS_NOSELECTION, NULL,
                                     MB_ICONEXCLAMATION);
                else
                {
                  strcat (strFilename, ".kbi");
                  lpKo  = (LPWORD) GlobalLock (hConstelbuf);

                  if (OpenFile(strFilename, (LPOFSTRUCT) &OfS, OF_EXIST) != -1)
                  {
                    LoadString (hInst,IDS_FILEEXIST,strmess,126);
                    if (MessageBox(hDlg,strmess,AppName,
                                MB_OKCANCEL | MB_ICONQUESTION) == IDCANCEL)
                      break;
                  }

                  ifil = OpenFile(strFilename, (LPOFSTRUCT) &OfS,
                                    OF_WRITE | OF_CREATE | OF_REOPEN);
                  _lwrite (ifil, (LPSTR)lpKo, constelcnt*CONTOURRECLEN);
                  close (ifil);
                  GlobalUnlock (hConstelbuf);

                  EndDialog(hDlg, TRUE);
                  return (TRUE);
                }
                break;
          }
          break;
        default:
          return (FALSE);                     /* Didn't process a message    */
          break;
    }
    return (FALSE);
}

/***************************************************************************/
BOOL FAR PASCAL KontDlg(hDlg, message, wParam, lParam)
HWND hDlg;
unsigned message;
WORD wParam;
LONG lParam;
{
LPWORD lpIX, lpKo;
LPSTR lpBuf;
unsigned i, j, k;
static double rec,dec;
static double rec1,dec1;
static double rec2,dec2;
static unsigned von, bis;
static int fillstate=0;
BOOL exist;
int ifil;
long len;

    switch (message) {
        case WM_COMMAND:
            switch (wParam)
            {
                case ID_KONTSELECT:
                    fillstate = (++fillstate)%2;

                    lpIX  = (LPWORD) GlobalLock (hDBIX);
                    lpKo  = (LPWORD) GlobalLock (hConstelbuf);
                    lpBuf = GlobalLock (hStarbuf);
                    i = lpIX[iy];

                    switch (fillstate)
                    {
                      case 1:
                        rec = rtod((double)(*(unsigned int far *)(lpBuf+i))*DECLEH) ;
                        sprintf(str, "%3.4f h", rec*24/360);
                        SetDlgItemText(hDlg, ID_RVON, str);
                        SetDlgItemText(hDlg, ID_RBIS, "");

                        dec = -90+rtod((double)(*(unsigned int far *)(lpBuf+i+2))*DECLEH);
                        sprintf(str, "%3.4f deg", dec);
                        SetDlgItemText(hDlg, ID_DVON, str);
                        SetDlgItemText(hDlg, ID_DBIS, "");

                        SetDlgItemInt (hDlg, ID_NVON, i/STARRECLEN, FALSE);
                        SetDlgItemInt (hDlg, ID_NBIS, 0, FALSE);
                        von = i/STARRECLEN;

                        EnableWindow(GetDlgItem (hDlg, ID_KMAK), FALSE);
                        EnableWindow(GetDlgItem (hDlg, ID_KDEL), FALSE);
                        break;

                      case 0:
                        rec = rtod((double)(*(unsigned int far *)(lpBuf+i))*DECLEH) ;
                        sprintf(str, "%3.4f h", rec*24/360);
                        SetDlgItemText(hDlg, ID_RBIS, str);

                        dec = -90+rtod((double)(*(unsigned int far *)(lpBuf+i+2))*DECLEH);
                        sprintf(str, "%3.4f deg", dec);
                        SetDlgItemText(hDlg, ID_DBIS, str);

                        SetDlgItemInt (hDlg, ID_NBIS, i/STARRECLEN, FALSE);
                        bis = i/STARRECLEN;

                        exist = FALSE;
                        for(j=0; j<constelcnt; j++)
                        {
                          if ((lpKo[2*j] == von && lpKo[(2*j)+1] == bis) ||
                              (lpKo[2*j] == bis && lpKo[(2*j)+1] == von))
                          {
                            exist = TRUE;
                            break;
                          }
                        }

                        if (exist)
                          EnableWindow(GetDlgItem (hDlg, ID_KDEL), TRUE);
                        else
                          EnableWindow(GetDlgItem (hDlg, ID_KMAK), TRUE);

                        break;
                    }

                    GlobalUnlock (hDBIX);
                    GlobalUnlock (hStarbuf);
                    GlobalUnlock (hConstelbuf);


                    break;

                case ID_KMAK:
                    if (lintop == MAXTOP)
                      OKMessBox(hDlg, IDS_ESTACKFUL, NULL);
                    else
                    {
                      ifil = OpenFile("contour.bin", (LPOFSTRUCT) &OfStruct,
                                                      OF_READWRITE | OF_REOPEN);
                      len = lseek (ifil, 0L, 2) + 4;
                      write (ifil, &von, 2);
                      write (ifil, &bis, 2);
                      lseek (ifil, 0L, 0);
                      close (ifil);

                      GlobalFree (hConstelbuf);
                      constelcnt = loadfile(hDlg,ConsFile,&hConstelbuf,&F3Stat)/CONTOURRECLEN;

                      EnableWindow(GetDlgItem (hDlg, ID_KDEL), TRUE);
                      EnableWindow(GetDlgItem (hDlg, ID_KMAK), FALSE);

                      lintop++;
                      lin [lintop-1][0] = von;
                      lin [lintop-1][1] = bis;
                      lin [lintop-1][2] = L_GREEN;

                      ColorLines (hDlg, qhDC);
                    }
                    break;

                case ID_KDEL:
                    if (lintop == MAXTOP)
                      OKMessBox(hDlg, IDS_ESTACKFUL, NULL);
                    else
                    {
                      lpKo  = (LPWORD) GlobalLock (hConstelbuf);
                      for(j=0; j<constelcnt; j++)
                      {
                        if ((lpKo[2*j] == von && lpKo[(2*j)+1] == bis) ||
                            (lpKo[2*j] == bis && lpKo[(2*j)+1] == von))
                        {
                          for (k=j; k<constelcnt-1; k++)
                          {
                            lpKo[2*k]     = lpKo[2*(k+1)];
                            lpKo[(2*k)+1] = lpKo[(2*(k+1))+1];
                          }
                          constelcnt--;
                          ifil = OpenFile("contour.bin", (LPOFSTRUCT) &OfStruct,
                                            OF_WRITE | OF_CREATE | OF_REOPEN);
                          _lwrite (ifil, (LPSTR)lpKo, constelcnt*CONTOURRECLEN);
                          close (ifil);
                          break;
                        }
                      }
                      GlobalUnlock (hConstelbuf);
                      EnableWindow(GetDlgItem (hDlg, ID_KDEL), FALSE);

                      lintop++;
                      lin [lintop-1][0] = von;
                      lin [lintop-1][1] = bis;
                      lin [lintop-1][2] = L_RED;

                      ColorLines (hDlg, qhDC);
                    }
                    break;

                case IDOK:
                    DestroyWindow(hDlg);
                    hKDlg = NULL;
                    ix = oldix = -1;
                    return (TRUE);
                    break;
            }
            break;

        case WM_CLOSE:
            PostMessage (GetParent (hDlg), WM_COMMAND, IDM_KONT, 0L);
            break;

        case WM_INITDIALOG:                        /* Request to initalize   */
            EnableWindow(GetDlgItem (hDlg, ID_KMAK), FALSE);
            EnableWindow(GetDlgItem (hDlg, ID_KDEL), FALSE);
            return (FALSE);
    }
    return FALSE;
}

/***************************************************************************/

BOOL FAR PASCAL DebugDlg(hDlg, message, wParam, lParam)
HWND hDlg;
unsigned message;
WORD wParam;
LONG lParam;
{
char temp[10];
char *strng;
int dec=0,sgn=0;

    switch (message) {
        case WM_COMMAND:
            switch (wParam) {
                case IDOK:
                    EndDialog(hDlg, NULL);
                    return(TRUE);
            }
            break;

        case WM_INITDIALOG:                        /* Request to initalize   */

            SetDlgItemInt (hDlg, ID_1900 ,dayssince1900, FALSE);

            strng = fcvt(hgeol,5,&dec,&sgn);
            fillstr(temp,strng,dec,sgn);
            SetDlgItemText(hDlg, ID_DHL  , temp);

            strng = fcvt(hgeolzone,5,&dec,&sgn);
            fillstr(temp,strng,dec,sgn);
            SetDlgItemText(hDlg, ID_DL   , temp);

            strng = fcvt(htime,5,&dec,&sgn);
            fillstr(temp,strng,dec,sgn);
            SetDlgItemText(hDlg, ID_DZZ  , temp);

            strng = fcvt(rgeob,5,&dec,&sgn);
            fillstr(temp,strng,dec,sgn);
            SetDlgItemText(hDlg, ID_DB   , temp);

            strng = fcvt(greenwichsidtime,5,&dec,&sgn);
            fillstr(temp,strng,dec,sgn);
            SetDlgItemText(hDlg, ID_DSTG , temp);

            strng = fcvt(rsidtime,5,&dec,&sgn);
            fillstr(temp,strng,dec,sgn);
            SetDlgItemText(hDlg, ID_DSTL , temp);

            SetFocus(GetDlgItem(hDlg, IDOK));
            return (FALSE);
    }
    return FALSE;
}


/***************************************************************************/
/* function calculates the equidistant projection of two given spherical
   coordinates. x and y are then logically exchanged to rotate the image by
   90 deg because we have north on top of the screen. This is also the
   reason why the positive y axis leads downwards. chdo. */

BOOL projection(rect,decl,x,y)
double rect,decl;
int *x,*y;
{
double sindec,cosdec;
double sin_1,cos_1;
double a_f,u_f,v_f,w_f,z_f;

  sindec = sin(decl);
  cosdec = cos(decl);
  sin_1  = sin(rsidtime-rect);
  cos_1  = cos(rsidtime-rect);

  v_f = sinlat * sindec + coslat * cosdec * cos_1;

  if(v_f >= sector)                            /* point is visible */
  {
    u_f = cosdec * sin_1;
    w_f = coslat * sindec - sinlat * cosdec * cos_1;

    z_f = acos(v_f);

    if( (u_f / sin(z_f)) >= 0 )
      a_f = acos( w_f / -sin(z_f));
    else
      a_f = 2*PI - acos( w_f / -sin(z_f));

    *y = (int) (z_f * cos(a_f) * STRETCH);
    *x = (int) (z_f * sin(a_f) * STRETCH);

    return(TRUE);
  }
  else return(FALSE);
}


/***************************************************************************/
/* function yields control to other applications while
   writing to metafile (TRUE) or determines if printing is aborted (FALSE) */

BOOL YieldControl(hDC,mode)
HDC hDC;
int mode;
{
MSG msg;

  if(mode == PRINTER)
  {
    (*lpAbortProc)(hDC,0);
    if(bAbort) return(FALSE);
  }
  else
  {
    if(PeekMessage(&msg,NULL,0,0,PM_REMOVE))
    {
      TranslateMessage(&msg);
      DispatchMessage(&msg);
    }
    return(TRUE);
  }
}


/***************************************************************************/
/* To draw an ellipse, the minimum diameter in device points required is 2.
   Therefore this function checks the diamet and corrects it if too small.
   The physical size of all objects is defined by parameters magmas and minmas.
   Example:
         Size in               magmas = 3, minmas = 5 -> inclination = -3/5
          pixel
             ^                 pixel = 3-3/5*newmag
            3³\
            2³  \
            1³    \
            0³      \
          ÄÄÄÅÄÄÄÄÄÄÄÄ\ÄÄÄÄ> Magnitude+1.5 (0...)
             0 1 2 3 4 5 6
 ***************************************************************************
    Coordinate system:       -y
                           -x 0 +x
                             +y
 ***************************************************************************/

int starpaint(hWnd,hDC,mode)
HWND hWnd;
HDC hDC;
int mode;
{
LPSTR lpBuf;
LPINT lpX, lpY;
LPWORD lpIX;
int x,y,diamet;
double rec,mag,dec, rec1, dec1;
BOOL bNotVisi;
unsigned i, a1, b1, a2, b2;
char otext[127];

   SelectObject(hDC, hEmptyBrush);
   if(bHorizon)
   {
     x = dtor(himaus)*STRETCH;
     Ellipse(hDC,-x,-x,x,x);
   }

   if(bNswo)
   {
     x = dtor(himaus*1.2)*STRETCH;
     y = dtor(himaus)*STRETCH;

#if GERMAN
     Ellipse(hDC,-x,(x-y)/6,-y-(x-y)/2,-(x-y)/6);       /* ost */
#elif ENGLISH
     MoveTo(hDC,-y-(x-y)/2, (x-y)/6);                   /* east */
     LineTo(hDC,-y-(x-y)/2,-(x-y)/6);
     LineTo(hDC,-x,-(x-y)/6);
     LineTo(hDC,-x, (x-y)/6);
     MoveTo(hDC,-x+(x-y)/4, (x-y)/6);
     LineTo(hDC,-x+(x-y)/4,-(x-y)/6);
#endif

     MoveTo(hDC,y+(x-y)/2,(x-y)/6);                     /* west */
     LineTo(hDC,x,(x-y)/12);
     LineTo(hDC,y+(x-y)/2,0);
     LineTo(hDC,x,-(x-y)/12);
     LineTo(hDC,y+(x-y)/2,-(x-y)/6);

     MoveTo(hDC,-(x-y)/6,-y-(x-y)/2);                   /* north */
     LineTo(hDC,-(x-y)/6,-x);
     LineTo(hDC,(x-y)/6,-y-(x-y)/2);
     LineTo(hDC,(x-y)/6,-x);

     Arc(hDC, -(x-y)/6, y+(x-y)/2, (x-y)/6, x-(x-y)/4,  /* south */
               (x-y)/6, x-(x-y)/3, 0      , x-(x-y)/4 );
     Arc(hDC, -(x-y)/6, x-(x-y)/4, (x-y)/6, x,
              -(x-y)/6, x-(x-y)/6, 0      , x-(x-y)/4 );
   }

  if (mode==SCREEN)
  {
    SelectObject(hDC, hWhiteBrush);
    SetBkColor(hDC, RGB(0,0,0));
  }
  else
  {
    SelectObject(hDC, hBlackBrush);
    SetBkColor(hDC, RGB(255,255,255));
  }

  if(wMode & IDM_STAR)
  {
    lpBuf = GlobalLock (hStarbuf);
    lpX   = (LPINT) GlobalLock (hXCo);
    lpY   = (LPINT) GlobalLock (hYCo);
    lpIX  = (LPWORD) GlobalLock (hDBIX);
    StarsOnScreen = 0;

    for(i=0;i<(unsigned int)F1Stat.st_size;i+=STARRECLEN)
    {
      mag = (double)(*(lpBuf+i+4)&63)*MAGNEH;

      if(mag<=(grenz+1.5))
      {
        rec =           (double)(*(unsigned int far *)(lpBuf+i  ))*DECLEH;
        dec = dtor(-90)+(double)(*(unsigned int far *)(lpBuf+i+2))*DECLEH;
        if(projection(rec,dec,&x,&y))
        {
          diamet = (magmas-magmas/minmas*(int)mag)>>1;
          diamet = ((diamet<1)?1:diamet)*wLogPoints;
          Ellipse(hDC,x-diamet, y-diamet, x+diamet, y+diamet);

          lpX [StarsOnScreen] = x;               /* keep coords */
          lpY [StarsOnScreen] = y;
          lpIX [StarsOnScreen] = i;              /* and offset in db */
          StarsOnScreen++;
        }
        if(!YieldControl(hDC,mode)) break;
      }
    }
    GlobalUnlock(hStarbuf);
    GlobalUnlock (hXCo);
    GlobalUnlock (hYCo);
    GlobalUnlock (hDBIX);
  }


  if(wMode & IDM_PLANET)
  {
    SelectObject(hDC, hEmptyBrush);
    lpBuf = GlobalLock(hObjbuf);

    for(i=0;i<(unsigned int)F2Stat.st_size;i+=STARRECLEN)
    {
      mag = (double)(*(lpBuf+i+4)&63)*MAGNEH;
      if(mag<=(grenz+1.5))
      {
        rec =           (double)(*(unsigned int far *)(lpBuf+i  ))*DECLEH;
        dec = dtor(-90)+(double)(*(unsigned int far *)(lpBuf+i+2))*DECLEH;
        if(projection(rec,dec,&x,&y))
        {
          diamet = (magmas-magmas/minmas*(int)mag)>>1;
          diamet = ((diamet<2)?2:diamet)*wLogPoints;
          Rectangle(hDC, x-diamet, y-diamet, x+diamet, y+diamet);
        }
        if(!YieldControl(hDC,mode)) break;
      }
    }
    GlobalUnlock(hObjbuf);
  }


  if(wMode & IDM_CONSTEL)
  {
    lpIX   = (LPWORD) GlobalLock(hConstelbuf);
    lpBuf = GlobalLock(hStarbuf);
                                            // Attn.: counting words now:
    for(i=0;i<constelcnt;i++)
    {
      a1 = lpIX[i*2] * STARRECLEN;
      b1 = lpIX[(i*2)+1] * STARRECLEN;

      rec  =           (double)(*(unsigned int far *)(lpBuf+a1 ))*DECLEH;
      dec  = dtor(-90)+(double)(*(unsigned int far *)(lpBuf+a1+2))*DECLEH;
      rec1 =           (double)(*(unsigned int far *)(lpBuf+b1  ))*DECLEH;
      dec1 = dtor(-90)+(double)(*(unsigned int far *)(lpBuf+b1+2))*DECLEH;

      if(projection(rec,dec,&a1,&b1) &&  projection(rec1,dec1,&a2,&b2))
      {
        MoveTo(hDC,a1,b1);
        LineTo(hDC,a2,b2);
      }
      if(!YieldControl(hDC,mode)) break;
    }
    GlobalUnlock(hConstelbuf);
    GlobalUnlock(hStarbuf);
  }

  if(bEclip)
  {
    SelectObject(hDC, hRedDotPen);

    bNotVisi = TRUE;
    for(i=0;i<ECLIPTICPOINTS;i++)
    {
      if(projection(eclip[i][0],eclip[i][1],&x,&y))
      {
        if (bNotVisi) MoveTo(hDC,x,y);
        else LineTo(hDC,x,y);
        bNotVisi = FALSE;
      }
      else
        bNotVisi = TRUE;
      if(!YieldControl(hDC,mode)) break;
    }
    if(projection(eclip[0][0],eclip[0][1],&x,&y) && !bNotVisi)
           LineTo(hDC,x,y);
    GlobalUnlock(hConstelbuf);
  }

  if(bEquat)
  {
    SelectObject(hDC, hBlueDotPen);

    bNotVisi = TRUE;
    for(i=0;i<ECLIPTICPOINTS;i++)
    {
      if(projection( dtor(i*360/ECLIPTICPOINTS), 0.000001, &x, &y))
      {
        if (bNotVisi) MoveTo(hDC,x,y);
        else LineTo(hDC,x,y);
        bNotVisi = FALSE;
      }
      else
        bNotVisi = TRUE;
      if(!YieldControl(hDC,mode)) break;
    }
    if(projection(0.000001,0.000001,&x,&y) && !bNotVisi)
           LineTo(hDC,x,y);
    GlobalUnlock(hConstelbuf);
  }

  if(bText)
  {
    x = dtor(himaus*1.2)*STRETCH;
    SelectObject(hDC, hFont);
    sprintf (otext,"%d.%d.%d, %d:%d, Breite %3.0f°; Länge %3.0f°",
                   tag, mon, jar, std, min, geob, geol);
    if (mode==SCREEN)
      SetTextColor(hDC, RGB(255, 255, 255));
    else
      SetTextColor(hDC, RGB(0, 0, 0));
    TextOut(hDC, -x, -x, otext, strlen(otext));
  }
}


/***************************************************************************/
BOOL GetCurrentPrinter()
{
  if(GetProfileString("windows","device",(LPSTR)"",PrintInfo,80))
  {
    if((pPrintType   = strtok(PrintInfo,",")) &&
       (pPrintDriver = strtok(NULL,",")     ) &&
       (pPrintPort   = strtok(NULL,",")     ))
    return(TRUE);
  }
  return(FALSE);
}

/***************************************************************************/
/* function determines the number of logical points required to represent one
   physical device point. This is necessary to control the size of stars and
   objects. */

void GetLogPoints(hDC,vpx,vpy)
HDC hDC;
WORD vpx,vpy;
{
POINT  ptPoint;                         /* point struct                */

  SetMapMode(hDC,MM_ISOTROPIC);
  SetWindowExt(hDC,(int)(dtor(himaus*1.2)*2*STRETCH),
                   (int)(dtor(himaus*1.2)*2*STRETCH));
  SetViewportExt(hDC,vpx,vpy);
  ptPoint.x = ptPoint.y = 1;
  DPtoLP(hDC,(LPPOINT) &ptPoint, 1);
  wLogPoints = min(ptPoint.x,ptPoint.y);
}

/***************************************************************************/
int StarPrint(hWnd)
{
HDC hPr;                                  /* handle to printer device */
short xPage,yPage;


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
   SetWindowExt(hPr,(int)(dtor(himaus*1.2)*2*STRETCH),
                    (int)(dtor(himaus*1.2)*2*STRETCH));
   SetViewportExt(hPr,xPage,yPage);
   SetViewportOrg(hPr,xPage/2,yPage/2);

   SelectObject(hPr,hBlackPen);
   SelectObject(hPr,hBlackBrush);
   starpaint(hWnd,hPr,PRINTER);
   Escape(hPr,NEWFRAME,NULL,(LPSTR)NULL,(LPSTR)NULL);
   Escape(hPr,ENDDOC,NULL,(LPSTR)NULL,(LPSTR)NULL);

   EnableWindow(hWnd, TRUE);

   DestroyWindow(hAbortDlgWnd);
   FreeProcInstance(AbortDlg);
   FreeProcInstance(AbortProc);
   DeleteDC(hPr);
   return(NULL);
}

/***************************************************************************/
int LocateNextStar (POINT pt)
{
unsigned k;
unsigned last=0;
long thisdist, lastdist = LONG_MAX;
LPINT lpX, lpY;
LPWORD lpIX;

  lpX   = (LPINT) GlobalLock (hXCo);
  lpY   = (LPINT) GlobalLock (hYCo);
  lpIX  = (LPWORD) GlobalLock (hDBIX);

  for (k=0; k < StarsOnScreen; k++)
  {
    thisdist = (long) (pt.x - lpX [k]) * (long) (pt.x - lpX [k]) +
               (long) (pt.y - lpY [k]) * (long) (pt.y - lpY [k]) ;

    if (thisdist < lastdist)
    {
      lastdist = thisdist;
      last = k;
    }
  }
  GlobalUnlock (hXCo);
  GlobalUnlock (hYCo);
  GlobalUnlock (hDBIX);
  return (last);
}


int ColorLines (HWND hWnd, HDC hDC)
{
HPEN hRed, hGreen;
LPSTR lpBuf;
double rec, dec, rec1, dec1;
unsigned i, a1, b1, a2, b2;
HANDLE oldpen;

  lpBuf = GlobalLock(hStarbuf);
  hRed   =  CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
  hGreen =  CreatePen(PS_SOLID, 1, RGB(0, 255, 0));

  oldpen = SelectObject(hDC, hRed);

  for (i=0; i<lintop; i++)
  {
      a1 = lin[i][0] * STARRECLEN;
      b1 = lin[i][1] * STARRECLEN;

      rec  =           (double)(*(unsigned int far *)(lpBuf+a1 ))*DECLEH;
      dec  = dtor(-90)+(double)(*(unsigned int far *)(lpBuf+a1+2))*DECLEH;
      rec1 =           (double)(*(unsigned int far *)(lpBuf+b1  ))*DECLEH;
      dec1 = dtor(-90)+(double)(*(unsigned int far *)(lpBuf+b1+2))*DECLEH;

      if(projection(rec,dec,&a1,&b1) &&  projection(rec1,dec1,&a2,&b2))
      {
        if (lin[i][2] == L_RED)
          oldpen = SelectObject(hDC, hRed);
        else
          oldpen = SelectObject(hDC, hGreen);

        MoveTo(hDC,a1,b1);
        LineTo(hDC,a2,b2);
      }
  }

  SelectObject(hDC, oldpen);
  DeleteObject(hRed);
  DeleteObject(hGreen);
}


int FocusStar (HWND hWnd, HDC hDC, int i)
{
LPINT lpX, lpY;
RECT Focus;
int  oldrop;

    lpX   = (LPINT) GlobalLock (hXCo);
    lpY   = (LPINT) GlobalLock (hYCo);

    Focus.left   = lpX [i] - 8 * wLogPoints;
    Focus.right  = lpX [i] + 8 * wLogPoints;
    Focus.top    = lpY [i] - 8 * wLogPoints;
    Focus.bottom = lpY [i] + 8 * wLogPoints;

    InvertRect (hDC, &Focus);

    GlobalUnlock (hXCo);
    GlobalUnlock (hYCo);
}

/***************************************************************************/
void DrawTheMap (HWND hWnd, HDC hDC, HBITMAP hmap)
{
BITMAP  bm;
HDC     hDCMem;
RECT rect;                                /* Window client area        */

  GetClientRect (hWnd, (LPRECT)&rect);
  GetObject (hmap, sizeof(BITMAP), (LPSTR)&bm);
  hDCMem = CreateCompatibleDC (hDC);

  SelectObject(hDCMem, hmap);
  BitBlt (hDC, rect.right/2 - bm.bmWidth/2,
               rect.bottom/2 - bm.bmHeight/2,
               bm.bmWidth, bm.bmHeight, hDCMem,0,0,SRCCOPY);

  DeleteDC (hDCMem);
}

/***************************************************************************/

long FAR PASCAL starsWndProc(hWnd, message, wParam, lParam)
HWND hWnd;                                /* window handle                   */
unsigned message;                         /* type of message                 */
WORD wParam;                              /* additional information          */
LONG lParam;                              /* additional information          */
{
FARPROC lpProcAbout;                      /* pointer to the "About" function */
FARPROC lpProcSave;
FARPROC lpProcLoad;
FARPROC lpParamDlg;
FARPROC lpDebugDlg;
HDC hDC;                                  /* handle to screen device context */
HDC hMFDC;                                /* handle to metafile DC    */

PAINTSTRUCT ps;                           /* paint structure           */
RECT Rect;                                /* Window client area        */

HANDLE hDriver;                           /* Device Mode variables     */
HANDLE hSaveCursor;                       /* old mouse cursor    */
FARPROC lpDeviceMode;
char drivername[13];

HANDLE hGMem;
LPMETAFILEPICT lpMFP;
int x,y;

POINT pt;
LOGBRUSH lbhollow;

static BOOL bFirst;
static HBITMAP hBitmap;


    switch (message) {
        case WM_CREATE:                     /* message: window being created */

            qhDC = GetDC (hWnd);

            hSmenu     = LoadMenu(hInst,"smenu");
            hSdisabled = LoadMenu(hInst,"empty");

            hWhiteBrush =  CreateSolidBrush (RGB (255, 255, 255));
            hBlackBrush =  CreateSolidBrush (RGB (0, 0, 0));
            hWhitePen   =  CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
            hBlackPen   =  CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
            hRedDotPen   =  CreatePen(PS_DOT, 1, RGB(255, 0, 0));
            hBlueDotPen  =  CreatePen(PS_DOT, 1, RGB(0,   0, 255));

            lbhollow.lbStyle = BS_HOLLOW;
            lbhollow.lbColor = RGB(0,0,0);
            hEmptyBrush =  CreateBrushIndirect(&lbhollow);

            EnableMenuItem (GetMenu(hWnd) ,IDM_QUERY, MF_GRAYED | MF_DISABLED);
            EnableMenuItem (GetMenu(hWnd) ,IDM_KONT , MF_GRAYED | MF_DISABLED);

            bFirst = TRUE;
            hBitmap = LoadBitmap (hInst,"saturn");

            hFont = CreateFont (500, 0, 0, 0, 400, 0, 0, 0, ANSI_CHARSET,
                                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                PROOF_QUALITY, FF_SWISS | VARIABLE_PITCH,
                                "Helvetica");

            break;

        case WM_LBUTTONDOWN:

            if (bDidmeta && wMode & IDM_STAR)
            {
              if (!hSDlg)
                SendMessage (hWnd, WM_COMMAND, IDM_QUERY, 0L);

              if (hSDlg)
              {
                pt.x = LOWORD (lParam);
                pt.y = HIWORD (lParam);
                DPtoLP (qhDC, (LPPOINT) &pt, 1);

                ix = LocateNextStar (pt);
                if (oldix != -1)   FocusStar (hWnd, qhDC, oldix);
                SendMessage (hSDlg, WM_COMMAND, ID_REREAD , 0L);
                FocusStar (hWnd, qhDC, ix);
                oldix = ix;
                SetFocus (hSDlg);
              }
            }
            break;

        case WM_RBUTTONDOWN:

            if (bDidmeta && wMode & IDM_STAR && wMode & IDM_CONSTEL)
            {
              if (!hKDlg)
                SendMessage (hWnd, WM_COMMAND, IDM_KONT, 0L);

              if (hKDlg)
              {
                pt.x = LOWORD (lParam);
                pt.y = HIWORD (lParam);
                DPtoLP (qhDC, (LPPOINT) &pt, 1);

                iy = LocateNextStar (pt);
                SendMessage (hKDlg, WM_COMMAND, ID_KONTSELECT , 0L);
                SetFocus (hKDlg);
              }
            }
            break;

        case WM_COMMAND:
            switch (wParam) {
               case IDM_ABOUT:
                 lpProcAbout = MakeProcInstance(About, hInst);

                 DialogBox(hInst,
                     "AboutBox",
                     hWnd,
                     lpProcAbout);

                 FreeProcInstance(lpProcAbout);
                 break;

               case IDM_QUERY:
                 bQuery = !bQuery;
                 if (bQuery)
                 {
                   SetMapMode (qhDC,MM_ISOTROPIC);
                   GetClientRect(hWnd,(LPRECT)&Rect);
                   SetWindowExt (qhDC,(int)(dtor(himaus*1.2)*2*STRETCH),
                                    (int)(dtor(himaus*1.2)*2*STRETCH));
                   SetViewportExt (qhDC,Rect.right,Rect.bottom);
                   SetViewportOrg (qhDC,Rect.right/2,Rect.bottom/2);

                   CheckMenuItem (GetMenu(hWnd) ,IDM_QUERY, MF_CHECKED);
                   hSDlg = CreateDialog(hInst, "SDATA", hWnd,
                                          MakeProcInstance(DataDlg, hInst) );
                   SetFocus (hWnd);
                 }
                 else
                 {
                   if (oldix != -1)   FocusStar (hWnd, qhDC, oldix);
                   SendMessage (hSDlg, WM_COMMAND, IDOK , 0L);
                   CheckMenuItem (GetMenu(hWnd) ,IDM_QUERY, MF_UNCHECKED);

                 }
                 break;

               case IDM_KONT:
                 bKont = !bKont;
                 if (bKont)
                 {
                   SetMapMode (qhDC,MM_ISOTROPIC);
                   GetClientRect(hWnd,(LPRECT)&Rect);
                   SetWindowExt (qhDC,(int)(dtor(himaus*1.2)*2*STRETCH),
                                    (int)(dtor(himaus*1.2)*2*STRETCH));
                   SetViewportExt (qhDC,Rect.right,Rect.bottom);
                   SetViewportOrg (qhDC,Rect.right/2,Rect.bottom/2);

                   CheckMenuItem (GetMenu(hWnd) ,IDM_KONT, MF_CHECKED);
                   hKDlg = CreateDialog(hInst, "KONTUR", hWnd,
                                          MakeProcInstance(KontDlg, hInst) );
                   SetFocus (hWnd);
                 }
                 else
                 {
                   SendMessage (hKDlg, WM_COMMAND, IDOK , 0L);
                   CheckMenuItem (GetMenu(hWnd) ,IDM_KONT, MF_UNCHECKED);
                 }
                 break;

               case IDM_PARAM:
                 lpParamDlg = MakeProcInstance((FARPROC) ParamDlg, hInst);
                 DialogBox(hInst,"PARAM",hWnd,lpParamDlg);
                 FreeProcInstance(lpParamDlg);
                 break;
               case IDM_HELPERS:
                 lpDebugDlg = MakeProcInstance((FARPROC) DebugDlg, hInst);
                 DialogBox(hInst,"DEBUG",hWnd,lpDebugDlg);
                 FreeProcInstance(lpDebugDlg);
                 break;
               case IDM_PRINT:
                 StarPrint(hWnd);
                 break;
               case IDM_COPY:

                 if((hMFDC = CreateMetaFile(NULL)) == NULL)
                 {
                   OKMessBox(hWnd, IDS_META,(PSTR)"Memory");
                   break;
                 }

                 SetMenu(hWnd,hSdisabled);

                 hSaveCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));


                 hDC = GetDC(hWnd);
                 GetClientRect(hWnd,(LPRECT)&Rect);
                 GetLogPoints(hDC,Rect.right,Rect.bottom);
                 ReleaseDC(hWnd,hDC);

                 SetWindowExt(hMFDC,(int)(dtor(himaus*1.2)*2*STRETCH),
                                    (int)(dtor(himaus*1.2)*2*STRETCH));
                 SetWindowOrg(hMFDC,(int)(dtor(himaus*1.2)*-STRETCH),
                                    (int)(dtor(himaus*1.2)*-STRETCH));


                 SelectObject(hMFDC,hBlackPen);
                 starpaint(hWnd,hMFDC,CLIPBOARD);
                 hMetaFileC = CloseMetaFile(hMFDC);

                 hGMem = GlobalAlloc (GHND, (DWORD) sizeof (METAFILEPICT));
                 lpMFP = (LPMETAFILEPICT) GlobalLock (hGMem);
                 lpMFP->mm   = MM_ISOTROPIC;
                 lpMFP->xExt = 6000;
                 lpMFP->yExt = 6000;
                 lpMFP->hMF  = hMetaFileC;
                 GlobalUnlock (hGMem);

                 OpenClipboard (hWnd);
                 EmptyClipboard();
                 SetClipboardData (CF_METAFILEPICT, hGMem);
                 CloseClipboard();

                 SetMenu(hWnd,hSmenu);
                 SetCursor(hSaveCursor);

                 break;

               case IDM_PRNSETUP:
                 if(!GetCurrentPrinter())
                   OKMessBox(hWnd, IDS_NOPRINTER, (PSTR)NULL);
                 else
                 {
                   strcpy(drivername,pPrintDriver);
                   strcat(drivername,".DRV");
                   hDriver = LoadLibrary(drivername);
                   if(!hDriver)
                     OKMessBox(hWnd, IDS_NODRIVER,(PSTR)drivername);
                   else
                   {
                     lpDeviceMode = GetProcAddress(hDriver,"DEVICEMODE");
                     if(lpDeviceMode != NULL)
                     {
                       (*lpDeviceMode)((HWND)hWnd,
                       (HANDLE)hDriver,
                       (LPSTR)pPrintType,
                       (LPSTR)pPrintPort);
                     }
                     else
                       OKMessBox(hWnd, IDS_NOSETUP, (PSTR)NULL);
                     FreeLibrary(hDriver);
                   }
                 }
                 break;

               case IDM_KLOAD:
                 lpProcLoad = MakeProcInstance(LoadDlg, hInst);
                 DialogBox(hInst, "KLOAD", hWnd, lpProcLoad);
                 FreeProcInstance(lpProcLoad);
                 break;

               case IDM_KSAVE:
                 lpProcSave = MakeProcInstance(SaveDlg, hInst);
                 DialogBox(hInst, "KSAVE", hWnd, lpProcSave);
                 FreeProcInstance(lpProcSave);
                 break;

               case IDM_EXIT:
                 DestroyWindow(hWnd);
                 break;
               case IDM_STAR:
               case IDM_PLANET:
               case IDM_CONSTEL:
                 if(wMode & wParam)
                 {
                   wMode ^= wParam;
                   CheckMenuItem(GetMenu(hWnd),wParam,MF_UNCHECKED);
                 }
                 else
                 {
                   wMode |= wParam;
                   CheckMenuItem(GetMenu(hWnd),wParam,MF_CHECKED);
                 }
                 break;
               case IDM_HORIZON:
                 bHorizon = !bHorizon;
                 CheckMenuItem(GetMenu(hWnd),wParam,
                      bHorizon?MF_CHECKED:MF_UNCHECKED);
                 break;
               case IDM_DIRECTION:
                 bNswo = !bNswo;
                 CheckMenuItem (GetMenu(hWnd),wParam,
                      bNswo?MF_CHECKED:MF_UNCHECKED);
                 break;
               case IDM_ECLIP:
                 bEclip = !bEclip;
                 CheckMenuItem (GetMenu(hWnd),wParam,
                      bEclip?MF_CHECKED:MF_UNCHECKED);
                 break;
               case IDM_EQUAT:
                 bEquat = !bEquat;
                 CheckMenuItem (GetMenu(hWnd),wParam,
                      bEquat?MF_CHECKED:MF_UNCHECKED);
                 break;
               case IDM_TEXT:
                 bText = !bText;
                 CheckMenuItem (GetMenu(hWnd),wParam,
                      bText?MF_CHECKED:MF_UNCHECKED);
                 break;
               case IDM_130:
                 himaus = 130.;
                 SendMessage (hWnd, WM_COMMAND, IDM_DRAW, 0L);
                 break;
               case IDM_90:
                 himaus = 90.;
                 SendMessage (hWnd, WM_COMMAND, IDM_DRAW, 0L);
                 break;
               case IDM_60:
                 himaus = 60.;
                 SendMessage (hWnd, WM_COMMAND, IDM_DRAW, 0L);
                 break;
               case IDM_30:
                 himaus = 30.;
                 SendMessage (hWnd, WM_COMMAND, IDM_DRAW, 0L);
                 break;
               case IDM_15:
                 himaus = 15.;
                 SendMessage (hWnd, WM_COMMAND, IDM_DRAW, 0L);
                 break;

               case IDM_DRAW:

                 EnableMenuItem (GetMenu(hWnd), IDM_QUERY, MF_ENABLED);
                 EnableMenuItem (GetMenu(hWnd), IDM_KONT , MF_ENABLED);

                 bFirst = FALSE;
                 DeleteObject (hBitmap);
                 if (ix != -1)
                 {
                   FocusStar (hWnd, hDC, ix);
                   ix = oldix = -1;
                 }

                 if(bDidmeta)
                 {
                   DeleteMetaFile(hMetaFileS);
                   unlink(tempfil);
                   bDidmeta=FALSE;
                 }
                 else
                   GetTempFileName(0,(LPSTR)AppName,0,(LPSTR)tempfil);

                 if((hMFDC = CreateMetaFile((LPSTR)tempfil)) == NULL)
                 {
                   OKMessBox(hWnd, IDS_META,(PSTR)tempfil);
                   break;
                 }

                 SetMenu(hWnd,hSdisabled);

                 hSaveCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));

                 hDC = GetDC(hWnd);
                 GetClientRect(hWnd,(LPRECT)&Rect);
                 GetLogPoints(hDC,Rect.right,Rect.bottom);
                 ReleaseDC(hWnd,hDC);

                 starpaint(hWnd,hMFDC,SCREEN);
                 hMetaFileS = CloseMetaFile(hMFDC);

                 SetMenu(hWnd,hSmenu);
                 CheckMenuItem(GetMenu(hWnd),IDM_STAR,
                      (wMode & IDM_STAR)?MF_CHECKED:MF_UNCHECKED);
                 CheckMenuItem(GetMenu(hWnd),IDM_PLANET,
                      (wMode & IDM_PLANET)?MF_CHECKED:MF_UNCHECKED);
                 CheckMenuItem(GetMenu(hWnd),IDM_CONSTEL,
                      (wMode & IDM_CONSTEL)?MF_CHECKED:MF_UNCHECKED);
                 CheckMenuItem(GetMenu(hWnd),IDM_HORIZON,
                      bHorizon?MF_CHECKED:MF_UNCHECKED);
                 CheckMenuItem(GetMenu(hWnd),IDM_DIRECTION,
                      bNswo?MF_CHECKED:MF_UNCHECKED);
                 CheckMenuItem(GetMenu(hWnd),IDM_ECLIP,
                      bEclip?MF_CHECKED:MF_UNCHECKED);
                 CheckMenuItem(GetMenu(hWnd),IDM_EQUAT,
                      bEquat?MF_CHECKED:MF_UNCHECKED);
                 CheckMenuItem (GetMenu(hWnd),IDM_TEXT,
                      bText?MF_CHECKED:MF_UNCHECKED);

                 bDidmeta = TRUE;
                 lintop = 0;
                 InvalidateRect(hWnd, (LPRECT)NULL, TRUE);
                 UpdateWindow(hWnd);

                 SetCursor(hSaveCursor);

                 break;
            }
            break;

        case WM_SIZE:
//          EnableMenuItem(GetMenu(hWnd) ,IDM_QUERY, MF_GRAYED | MF_DISABLED);
            if (hSDlg)
              SendMessage (hWnd, WM_COMMAND, IDM_QUERY, 0L);
            if (hKDlg)
              SendMessage (hWnd, WM_COMMAND, IDM_KONT, 0L);
            break;

        case WM_PAINT:

            hDC = BeginPaint (hWnd, &ps);
            GetClientRect(hWnd,(LPRECT)&Rect);
            if(bDidmeta)
            {
              hSaveCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));

              SetMapMode(hDC,MM_ISOTROPIC);
              SetWindowExt(hDC,(int)(dtor(himaus*1.2)*2*STRETCH),
                               (int)(dtor(himaus*1.2)*2*STRETCH));
              SetViewportExt(hDC,Rect.right,Rect.bottom);
              SetViewportOrg(hDC,Rect.right/2,Rect.bottom/2);

              SelectObject(hDC,hWhitePen);
              SelectObject(hDC,hWhiteBrush);

              PlayMetaFile(hDC,hMetaFileS);
              if (ix != -1) FocusStar (hWnd, hDC, ix);
              ColorLines (hWnd, hDC);

              SetCursor (hSaveCursor);
            }

            if (bFirst)
              DrawTheMap (hWnd, qhDC, hBitmap);

            EndPaint (hWnd,  &ps);
            break;

        case WM_DESTROY:                  /* message: window being destroyed */

            ReleaseDC (hWnd,  qhDC);

            if(bDidmeta)
            {
              DeleteMetaFile(hMetaFileS);
              unlink(tempfil);
            }

            DeleteObject(hSmenu);
            DeleteObject(hSdisabled);

            DeleteObject(hWhiteBrush);
            DeleteObject(hBlackBrush);
            DeleteObject(hEmptyBrush);
            DeleteObject(hWhitePen);
            DeleteObject(hBlackPen);
            DeleteObject(hRedDotPen);
            DeleteObject(hBlueDotPen);
            DeleteObject (hBitmap);
            DeleteObject (hFont);

            PostQuitMessage(0);
            break;

        default:                          /* Passes it on if unproccessed    */
            return (DefWindowProc(hWnd, message, wParam, lParam));
    }
    return (NULL);
}


/***************************************************************************/

int FAR PASCAL AbortProc(hPr, Code)
HDC hPr;                            /* for multiple printer display contexts */
int Code;                           /* printing status                       */
{
MSG msg;

    while (!bAbort && PeekMessage(&msg, NULL, NULL, NULL, PM_REMOVE))
        if (!IsDialogMessage(hAbortDlgWnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    return (!bAbort);
}

/***************************************************************************/

int FAR PASCAL AbortDlg(hDlg, msg, wParam, lParam)
HWND hDlg;
unsigned msg;
WORD wParam;
LONG lParam;
{
    switch(msg)
    {
        case WM_COMMAND:
            return(bAbort = TRUE);
            break;

        case WM_INITDIALOG:

            SetFocus(GetDlgItem(hDlg, IDCANCEL));
            return (TRUE);
        default:
            break;
    }
    return (FALSE);
}

/***************************************************************************/

BOOL FAR PASCAL About(hDlg, message, wParam, lParam)
HWND hDlg;
unsigned message;
WORD wParam;
LONG lParam;
{
    switch (message) {
        case WM_INITDIALOG:

          return(TRUE);
          break;

        case WM_COMMAND:                      /* message: received a command */
            if(wParam == IDOK)
            {                                 /* "OK" box selected?          */
                EndDialog(hDlg, NULL);        /* Exits the dialog box        */
                return(TRUE);
            }
            break;

        default:
            break;
    }
    return (FALSE);                           /* Didn't process a message    */
}


/***************************************************************************/
/* Here is an intelligent message function:
   if the argument strng is NULL, it prints the message wID, otherwise
   it supposes wID is a printf format string wich takes strng as a string
   variable */


void OKMessBox(hWnd,wID,strng)
HWND hWnd;
WORD wID;
PSTR strng;
{
char szFormat[60];
char szBuffer[80];

  LoadString(hInst,wID,szFormat,60);
  if(strng == NULL)
    MessageBox(hWnd,szFormat,AppName,
                MB_OK | MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
  else
  {
    sprintf(szBuffer,szFormat,strng);
    MessageBox(hWnd,szBuffer,AppName,MB_OK | MB_ICONEXCLAMATION);
  }
}

/***************************************************************************/
void CurrentTime()
{
long elapstime;
struct tm *now;

  time(&elapstime);
  now = localtime(&elapstime);
  std = now->tm_hour;
  min = now->tm_min;
  sec = now->tm_sec;
  tag = now->tm_mday;
  mon = now->tm_mon+1;
  jar = now->tm_year;
}

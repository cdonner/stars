/*
 * stars.h
 *
 * Declarations, constants and macros
 *
 */

#define GERMAN   1                               /* Language definitions */
#define ENGLISH  0

int  PASCAL WinMain(HANDLE, HANDLE, LPSTR, int);
BOOL starsInit(HANDLE);
void filladdvars();
long FAR PASCAL starsWndProc(HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL About(HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL AbortDlg(HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL ParamDlg(HWND, unsigned, WORD, LONG);
BOOL FAR PASCAL DebugDlg(HWND, unsigned, WORD, LONG);
int  FAR PASCAL AbortProc(HDC, int);
void OKMessBox(HWND,WORD,PSTR);
void CurrentTime();

#define ID_GRENZ        101
#define ID_HIMAUS       102
#define ID_MAGNI        103
#define ID_BREITE       104
#define ID_LAENGE       105
#define ID_LAENGEZONE   106
#define ID_DAY          107
#define ID_MONTH        108
#define ID_YEAR         109
#define ID_HOUR         110
#define ID_MIN          111
#define ID_SEC          112
#define ID_MAGNIMIN     113

#define ID_1900          140                    /* View vars dlg */
#define ID_DHL           141
#define ID_DL            142
#define ID_DZZ           143
#define ID_DB            144
#define ID_DSTG          145
#define ID_DSTL          146

#define ID_NAME          101
#define ID_BEZ           102
#define ID_RECT          103
#define ID_DEC           104
#define ID_MAG           105
#define ID_BILD          106
#define ID_IX            107
#define ID_SAVE          108

#define ID_RVON          101
#define ID_RBIS          102
#define ID_DVON          103
#define ID_DBIS          104
#define ID_NVON          105
#define ID_NBIS          106
#define ID_KDEL          107
#define ID_KMAK          108

#define ID_COMBO         101
#define ID_KEDIT         101

#define ID_OLIST         130                    /* Objects Dialog */
#define ID_OREC          131
#define ID_ODEC          132
#define ID_OMAG          133
#define ID_OTEXT         134
#define ID_ONEU          135
#define ID_OERS          136
#define ID_ODEL          137

#define IDM_NONE        0                       /* Menu ID's */
#define IDM_PARAM        1
#define IDM_PRINT        2
#define IDM_EXIT         3
#define IDM_STAR         4
#define IDM_PRNSETUP     5
#define IDM_DRAW         6
#define IDM_HORIZON      7
#define IDM_PLANET       8
#define IDM_DIRECTION    9
#define IDM_HELPERS     10
#define IDM_COPY        11
#define IDM_QUERY       12
#define IDM_ECLIP       13
#define IDM_EQUAT       14
#define IDM_KONT        15
#define IDM_KSAVE       16
#define IDM_CONSTEL     17
#define IDM_KLOAD       18
#define IDM_TEXT        19
#define IDM_130         20
#define IDM_90          21
#define IDM_60          22
#define IDM_30          23
#define IDM_15          24

#define IDM_ABOUT       100                     /* Parameter Dialog */

#define IDS_FILENOTFOUND        1               /* String identifiers */
#define IDS_READ                2
#define IDS_META                3
#define IDS_NODRIVER            4
#define IDS_ALLOC               5
#define IDS_FATAL               6
#define IDS_NOPRINTER           7
#define IDS_NOPRINT             8
#define IDS_NOSETUP             9
#define IDS_ABOUTTEXT           10
#define IDS_BAND                11
#define IDS_NBAND               12

#define IDS_ETIME               16
#define IDS_EDATE               17
#define IDS_ESECTOR             18
#define IDS_ELAT                19
#define IDS_ELON                20
#define IDS_ELONZ               21
#define IDS_EMAGMAS             22
#define IDS_EMINMAS             23
#define IDS_ESTACKFUL           24
#define IDS_NOSELECTION         25
#define IDS_EFILENAME           26
#define IDS_FILEEXIST           27


#define ID_REREAD               999             /* WM_COMMAND message */
#define ID_KONTSELECT           998             /* WM_COMMAND message */

                                                /* other */

#define PI              3.14159265              /* g.o. Euler */
#define DECLEH          0.00009584              /* units declination + rect */
#define MAGNEH          0.25                    /* units magnitude */
#define STRETCH         5000                    /* window extent */

#define PRINTER         1                       /* starpaint output modes */
#define SCREEN          2
#define CLIPBOARD       3

#define STARRECLEN      5                       /* File info            */
#define CONTOURRECLEN   4

#define ECLIPTICPOINTS  120

#define MAXTOP          200

#define L_GREEN         0
#define L_RED           1

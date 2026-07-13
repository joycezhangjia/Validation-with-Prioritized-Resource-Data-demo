/* original parser id follows */
/* yysccsid[] = "@(#)yaccpar	1.9 (Berkeley) 02/21/93" */
/* (use YYMAJOR/YYMINOR for ifdefs dependent on parser version) */

#define YYBYACC 1
#define YYMAJOR 2
#define YYMINOR 0
#define YYPATCH 20260126

#define YYEMPTY        (-1)
#define yyclearin      (yychar = YYEMPTY)
#define yyerrok        (yyerrflag = 0)
#define YYRECOVERING() (yyerrflag != 0)
#define YYENOMEM       (-2)
#define YYEOF          0
#undef YYBTYACC
#define YYBTYACC 0
#define YYDEBUGSTR YYPREFIX "debug"
#define YYPREFIX "yy"

#define YYPURE 0

#line 26 "parse.y"
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <netinet/ip_ipsp.h>
#include <netinet/icmp6.h>
#include <arpa/inet.h>

#include <ctype.h>
#include <endian.h>
#include <err.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include <netdb.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>

#include "bgpd.h"
#include "session.h"
#include "rde.h"
#include "log.h"

#define MACRO_NAME_LEN		128

TAILQ_HEAD(files, file)		 files = TAILQ_HEAD_INITIALIZER(files);
static struct file {
	TAILQ_ENTRY(file)	 entry;
	FILE			*stream;
	char			*name;
	size_t			 ungetpos;
	size_t			 ungetsize;
	u_char			*ungetbuf;
	int			 eof_reached;
	int			 lineno;
	int			 errors;
} *file, *topfile;
struct file	*pushfile(const char *, int);
int		 popfile(void);
int		 check_file_secrecy(int, const char *);
int		 yyparse(void);
int		 yylex(void);
int		 yyerror(const char *, ...)
    __attribute__((__format__ (printf, 1, 2)))
    __attribute__((__nonnull__ (1)));
int		 kw_cmp(const void *, const void *);
int		 lookup(char *);
int		 igetc(void);
int		 lgetc(int);
void		 lungetc(int);
int		 findeol(void);
int		 expand_macro(void);

TAILQ_HEAD(symhead, sym)	 symhead = TAILQ_HEAD_INITIALIZER(symhead);
struct sym {
	TAILQ_ENTRY(sym)	 entry;
	int			 used;
	int			 persist;
	char			*nam;
	char			*val;
};
int		 symset(const char *, const char *, int);
char		*symget(const char *);

struct filter_rib_l {
	struct filter_rib_l	*next;
	char			 name[PEER_DESCR_LEN];
};

struct filter_peers_l {
	struct filter_peers_l	*next;
	struct filter_peers	 p;
};

struct filter_prefix_l {
	struct filter_prefix_l	*next;
	struct filter_prefix	 p;
};

struct filter_prefixlen {
	enum comp_ops		op;
	int			len_min;
	int			len_max;
};

struct filter_as_l {
	struct filter_as_l	*next;
	struct filter_as	 a;
};

struct filter_match_l {
	struct filter_match	 m;
	struct filter_prefix_l	*prefix_l;
	struct filter_as_l	*as_l;
	struct filter_prefixset	*prefixset;
} fmopts;

struct aspa_tas_l {
	struct aspa_tas_l	*next;
	uint32_t		 as;
	uint32_t		 num;
};

struct flowspec_context {
	uint8_t			*components[FLOWSPEC_TYPE_MAX];
	uint16_t		 complen[FLOWSPEC_TYPE_MAX];
	uint8_t			 aid;
	uint8_t			 type;
	uint8_t			 addr_type;
};

struct peer	*alloc_peer(void);
struct peer	*new_peer(void);
struct peer	*new_group(void);
int		 add_mrtconfig(enum mrt_type, char *, int, struct peer *,
		    char *);
struct rde_rib	*add_rib(char *);
struct rde_rib	*find_rib(char *);
int		 rib_add_fib(struct rde_rib *, u_int);
int		 get_id(struct peer *);
int		 merge_prefixspec(struct filter_prefix *,
		    struct filter_prefixlen *);
int		 expand_rule(struct filter_rule *, struct filter_rib_l *,
		    struct filter_peers_l *, struct filter_match_l *,
		    struct filter_set_head *);
int		 str2key(char *, char *, size_t);
int		 neighbor_consistent(struct peer *);
int		 merge_filterset(struct filter_set_head *, struct filter_set *);
void		 optimize_filters(struct filter_head *);
struct filter_rule	*get_rule(enum action_types);

int		 parsecommunity(struct community *, int, char *);
int		 parseextcommunity(struct community *, char *,
		    char *);
static int	 new_as_set(char *);
static void	 add_as_set(uint32_t);
static void	 done_as_set(void);
static struct prefixset	*new_prefix_set(char *, int);
static void	 add_roa_set(struct prefixset_item *, uint32_t, uint8_t,
		    time_t);
static struct rtr_config	*get_rtr(struct bgpd_addr *);
static int	 insert_rtr(struct rtr_config *);
static int	 merge_aspa_set(uint32_t, struct aspa_tas_l *, time_t);
static int	 map_tos(char *, int *);
static int	 getservice(char *);
static int	 parse_flags(char *);
static struct flowspec_config	*flow_to_flowspec(struct flowspec_context *);
static void	 flow_free(struct flowspec_context *);
static int	 push_prefix(struct bgpd_addr *, uint8_t);
static int	 push_binop(uint8_t, long long);
static int	 push_unary_numop(enum comp_ops, long long);
static int	 push_binary_numop(enum comp_ops, long long, long long);
static int	 geticmptypebyname(char *, uint8_t);
static int	 geticmpcodebyname(u_long, char *, uint8_t);
static int	 merge_auth_conf(struct auth_config *, struct auth_config *);

static struct bgpd_config	*conf;
static struct network_head	*netconf;
static struct peer_head		*new_peers, *cur_peers;
static struct rtr_config_head	*cur_rtrs;
static struct peer		*curpeer;
static struct peer		*curgroup;
static struct rde_rib		*currib;
static struct l3vpn		*curvpn;
static struct prefixset		*curpset, *curoset;
static struct roa_tree		*curroatree;
static struct rtr_config	*currtr;
static struct filter_head	*filter_l;
static struct filter_head	*peerfilter_l;
static struct filter_head	*groupfilter_l;
static struct filter_rule	*curpeer_filter[2];
static struct filter_rule	*curgroup_filter[2];
static struct flowspec_context	*curflow;
static int			 noexpires;

typedef struct {
	union {
		long long		 number;
		char			*string;
		struct bgpd_addr	 addr;
		uint8_t			 u8;
		struct filter_rib_l	*filter_rib;
		struct filter_peers_l	*filter_peers;
		struct filter_match_l	 filter_match;
		struct filter_prefixset	*filter_prefixset;
		struct filter_prefix_l	*filter_prefix;
		struct filter_as_l	*filter_as;
		struct filter_set	*filter_set;
		struct filter_set_head	*filter_set_head;
		struct aspa_tas_l	*aspa_elm;
		struct {
			struct bgpd_addr	prefix;
			uint8_t			len;
		}			prefix;
		struct filter_prefixlen	prefixlen;
		struct prefixset_item	*prefixset_item;
		struct auth_config	authconf;
		struct {
			enum auth_enc_alg	enc_alg;
			uint8_t			enc_key_len;
			char			enc_key[IPSEC_ENC_KEY_LEN];
		}			encspec;
		struct {
			int			set;
			int			val;
		}			priority;
	} v;
	int lineno;
} YYSTYPE;

#line 241 "parse.c"

/* compatibility with bison */
#ifdef YYPARSE_PARAM
/* compatibility with FreeBSD */
# ifdef YYPARSE_PARAM_TYPE
#  define YYPARSE_DECL() yyparse(YYPARSE_PARAM_TYPE YYPARSE_PARAM)
# else
#  define YYPARSE_DECL() yyparse(void *YYPARSE_PARAM)
# endif
#else
# define YYPARSE_DECL() yyparse(void)
#endif

/* Parameters sent to lex. */
#ifdef YYLEX_PARAM
# define YYLEX_DECL() yylex(void *YYLEX_PARAM)
# define YYLEX yylex(YYLEX_PARAM)
#else
# define YYLEX_DECL() yylex(void)
# define YYLEX yylex()
#endif

#if !(defined(yylex) || defined(YYSTATE))
int YYLEX_DECL();
#endif

/* Parameters sent to yyerror. */
#ifndef YYERROR_DECL
#define YYERROR_DECL() yyerror(const char *s)
#endif
#ifndef YYERROR_CALL
#define YYERROR_CALL(msg) yyerror(msg)
#endif

extern int YYPARSE_DECL();

#define AS 257
#define ROUTERID 258
#define HOLDTIME 259
#define YMIN 260
#define LISTEN 261
#define ON 262
#define FIBUPDATE 263
#define FIBPRIORITY 264
#define RTABLE 265
#define NONE 266
#define UNICAST 267
#define VPN 268
#define RD 269
#define EXPORT 270
#define EXPORTTRGT 271
#define IMPORTTRGT 272
#define DEFAULTROUTE 273
#define RDE 274
#define RIB 275
#define EVALUATE 276
#define IGNORE 277
#define COMPARE 278
#define RTR 279
#define PORT 280
#define MINVERSION 281
#define STALETIME 282
#define GROUP 283
#define NEIGHBOR 284
#define NETWORK 285
#define EBGP 286
#define IBGP 287
#define FLOWSPEC 288
#define PROTO 289
#define FLAGS 290
#define FRAGMENT 291
#define TOS 292
#define LENGTH 293
#define ICMPTYPE 294
#define CODE 295
#define LOCALAS 296
#define REMOTEAS 297
#define DESCR 298
#define LOCALADDR 299
#define MULTIHOP 300
#define PASSIVE 301
#define MAXPREFIX 302
#define RESTART 303
#define ANNOUNCE 304
#define REFRESH 305
#define AS4BYTE 306
#define CONNECTRETRY 307
#define ENHANCED 308
#define ADDPATH 309
#define EXTENDED 310
#define SEND 311
#define RECV 312
#define PLUS 313
#define POLICY 314
#define ROLE 315
#define GRACEFUL 316
#define NOTIFICATION 317
#define MESSAGE 318
#define DEMOTE 319
#define ENFORCE 320
#define NEIGHBORAS 321
#define ASOVERRIDE 322
#define REFLECTOR 323
#define DEPEND 324
#define DOWN 325
#define DUMP 326
#define IN 327
#define OUT 328
#define SOCKET 329
#define RESTRICTED 330
#define LOG 331
#define TRANSPARENT 332
#define FILTERED 333
#define TCP 334
#define MD5SIG 335
#define PASSWORD 336
#define KEY 337
#define TTLSECURITY 338
#define ALLOW 339
#define DENY 340
#define MATCH 341
#define QUICK 342
#define FROM 343
#define TO 344
#define ANY 345
#define CONNECTED 346
#define STATIC 347
#define COMMUNITY 348
#define EXTCOMMUNITY 349
#define LARGECOMMUNITY 350
#define DELETE 351
#define MAXCOMMUNITIES 352
#define MAXEXTCOMMUNITIES 353
#define MAXLARGECOMMUNITIES 354
#define PREFIX 355
#define PREFIXLEN 356
#define PREFIXSET 357
#define ASPASET 358
#define ROASET 359
#define ORIGINSET 360
#define OVS 361
#define AVS 362
#define EXPIRES 363
#define ASSET 364
#define SOURCEAS 365
#define TRANSITAS 366
#define PEERAS 367
#define PROVIDERAS 368
#define CUSTOMERAS 369
#define MAXASLEN 370
#define MAXASSEQ 371
#define SET 372
#define LOCALPREF 373
#define MED 374
#define METRIC 375
#define NEXTHOP 376
#define REJECT 377
#define BLACKHOLE 378
#define NOMODIFY 379
#define SELF 380
#define PREPEND_SELF 381
#define PREPEND_PEER 382
#define PFTABLE 383
#define WEIGHT 384
#define RTLABEL 385
#define ORIGIN 386
#define PRIORITY 387
#define ERROR 388
#define INCLUDE 389
#define IPSEC 390
#define ESP 391
#define AH 392
#define SPI 393
#define IKE 394
#define IPV4 395
#define IPV6 396
#define EVPN 397
#define QUALIFY 398
#define VIA 399
#define NE 400
#define LE 401
#define GE 402
#define XRANGE 403
#define LONGER 404
#define MAXLEN 405
#define MAX 406
#define STRING 407
#define NUMBER 408
#define YYERRCODE 256
typedef int YYINT;
static const YYINT yylhs[] = {                           -1,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    1,    2,    2,    3,    3,   27,   27,   11,   69,   70,
   88,   71,   71,   87,   87,   91,   72,   72,   90,   90,
   31,   93,   73,   73,   94,   75,   75,   14,   14,   92,
   92,   74,   74,   95,   95,   96,   67,   67,   66,   66,
   76,   97,   76,   98,   98,   99,   99,   99,   99,   99,
   99,   81,   81,   81,   81,   81,   81,   81,   81,   81,
   81,   81,   81,   81,   81,   81,   81,   81,   81,   81,
   81,   81,   81,   81,   81,  101,   77,  100,  100,  100,
  102,  102,   80,   78,   78,   78,   78,   78,  104,   79,
  105,  105,  106,  106,   22,   22,  109,  107,  111,  110,
  108,  108,  108,  112,  112,  113,  113,  115,  115,  114,
  114,  114,   21,   21,  103,  103,  116,  116,  117,  117,
  119,  117,  120,  117,  117,  117,  117,  117,  118,  118,
  118,  118,   25,  121,  121,  124,  124,  123,  123,  123,
   26,   26,   23,   23,  122,  122,  126,  126,  125,  125,
  125,   24,   12,   12,   13,   13,   28,   29,   29,   30,
   30,    4,    4,  127,   82,  128,  128,  128,  128,  129,
  129,  129,  129,  129,  130,  132,   83,  133,   84,  134,
  134,  134,  134,  134,   19,   19,   20,   20,  131,  131,
  131,  136,  136,  136,  136,  135,  135,  135,  135,  135,
  135,  135,  135,  135,  135,  135,  135,  135,  135,  135,
  135,  135,  135,  135,  135,  135,  135,  135,  135,  135,
  135,  135,  135,  135,  135,  135,  135,  135,  135,  135,
  135,  135,  135,  135,  135,  135,  135,  135,  135,  135,
  135,  135,  135,  135,    8,    8,    6,    6,    7,    7,
    7,    7,   10,   10,   64,   64,   64,   64,    5,    5,
   65,   65,   85,   32,   32,   32,   33,   33,   34,   34,
   37,   37,   37,   38,   38,   39,   42,   42,   41,   41,
   40,   40,   40,   40,   40,   40,   58,   58,   58,   58,
   59,   59,   59,   57,   57,   56,   48,   48,   50,   50,
   49,   49,   49,   51,   51,   51,   47,   47,   46,   46,
   46,   46,   45,  137,   45,   43,   43,   44,   44,   44,
   44,   44,   44,   44,   44,   44,   44,   44,   44,   44,
   44,   44,   44,   52,   52,   52,   52,   52,   63,   63,
   63,   63,   54,   54,   54,   55,   55,   36,   36,   35,
   35,   16,   16,   15,   15,   53,   53,   53,   53,   53,
   53,   53,   53,   53,   53,   53,   53,   53,   53,   53,
   53,   53,   53,   53,   53,   53,   53,   53,   53,   53,
   53,    9,   17,   68,   68,   18,   86,   86,   89,   89,
   89,   89,   60,   60,   60,   60,   60,   60,   61,   61,
   62,   62,
};
static const YYINT yylen[] = {                            2,
    0,    2,    3,    3,    3,    3,    3,    3,    3,    3,
    3,    3,    3,    3,    3,    3,    3,    3,    3,    3,
    1,    1,    1,    1,    1,    2,    1,    1,    3,    2,
    0,    8,    5,    1,    3,    0,    8,    5,    1,    3,
    2,    0,    7,    4,    0,    8,    5,    0,    2,    4,
    6,    6,    4,    1,    3,    9,    1,    3,    1,    2,
    2,    0,    8,    1,    3,    2,    2,    2,    2,    2,
    1,    2,    3,    2,    2,    3,    2,    3,    5,    2,
    2,    2,    3,    2,    4,    6,    3,    3,    4,    3,
    5,    4,    2,    2,    3,    0,    5,    1,    3,    2,
    0,    2,    5,    3,    4,    5,    5,    4,    0,    5,
    2,    6,    1,    3,    1,    1,    0,    3,    0,    3,
    1,    3,    2,    1,    1,    1,    5,    1,    3,    1,
    2,    3,    1,    1,    0,    1,    1,    2,    1,    1,
    0,    3,    0,    3,    1,    2,    1,    2,    3,    2,
    1,    1,    1,    2,    6,    1,    3,    1,    3,    3,
    1,    1,    1,    1,    1,    5,    1,    3,    1,    2,
    3,    1,    1,    1,    0,    1,    1,    3,    3,    1,
    1,    0,    1,    0,    8,    0,    2,    3,    3,    2,
    3,    3,    2,    1,    0,    0,    5,    0,    6,    0,
    2,    3,    3,    3,    0,    2,    0,    2,    4,    3,
    0,    0,    2,    3,    3,    2,    2,    3,    2,    2,
    2,    2,    1,    1,    2,    2,    2,    3,    2,    4,
    3,    3,    4,    3,    4,    3,    4,    7,    3,    4,
    4,    2,    2,    2,    2,    3,    3,    2,    3,    4,
    1,    2,    2,    6,    1,    1,    2,    3,    2,    2,
    2,    3,    2,    3,    0,    2,    1,    1,    1,    1,
    1,    1,    1,    1,    4,    4,    3,    8,    1,    1,
    0,    2,    7,    1,    1,    1,    0,    1,    1,    1,
    0,    2,    6,    1,    3,    1,    1,    5,    1,    3,
    1,    1,    2,    2,    1,    1,    2,    2,    2,    4,
    1,    3,    4,    1,    3,    2,    1,    3,    1,    3,
    2,    4,    3,    1,    3,    4,    1,    3,    1,    1,
    2,    3,    0,    0,    2,    1,    2,    1,    1,    2,
    2,    2,    3,    3,    2,    2,    2,    2,    2,    3,
    2,    3,    2,    0,    1,    2,    3,    4,    1,    1,
    1,    1,    0,    2,    6,    3,    1,    1,    1,    0,
    1,    0,    1,    1,    1,    2,    3,    3,    2,    3,
    3,    2,    3,    3,    2,    3,    3,    2,    2,    2,
    2,    2,    2,    2,    1,    2,    2,    3,    4,    4,
    2,    1,    1,    0,    2,    1,    0,    2,    0,    1,
    2,    3,    1,    1,    1,    1,    1,    1,    1,    1,
    1,    1,
};
static const YYINT yydefred[] = {                         1,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,  284,  285,  286,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    2,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,   20,   22,   21,   23,    0,  177,   74,
    0,   75,    0,   28,   81,   80,   93,    0,    0,    0,
    0,    0,    0,   77,   27,    0,    0,  267,  268,    0,
    0,    0,    0,  109,   94,    0,    0,    0,   84,   82,
    0,    0,    0,    0,    0,    0,    0,   30,    0,  288,
    0,    3,    4,    5,    6,    7,    8,    9,   10,   11,
   12,   13,   14,   15,   16,   17,   18,   19,    0,   73,
   76,    0,    0,    0,   90,    0,   87,   88,    0,   26,
    0,    0,    0,    0,  274,  273,    0,    0,    0,    0,
  104,    0,    0,  173,  174,    0,    0,  176,   95,    0,
    0,    0,    0,    0,    0,    0,   83,    0,    0,    0,
    0,  180,  181,  196,    0,  184,    0,    0,   89,    0,
  200,  105,  178,  179,    0,    0,  108,  395,  368,    0,
  369,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,  364,    0,  141,  143,    0,    0,    0,
  117,  119,    0,  147,  139,  140,    0,  137,  145,    0,
  183,   85,    0,    0,  408,    0,   53,    0,   54,   44,
    0,    0,    0,   92,  296,    0,  292,  289,  290,    0,
    0,  134,  133,   79,    0,   91,    0,    0,    0,   97,
   98,    0,    0,  106,  107,  371,    0,  376,    0,    0,
  379,    0,    0,  382,    0,    0,  390,  389,  391,  392,
  388,  393,  394,  396,  385,    0,    0,  397,  402,  401,
    0,    0,  115,  116,    0,  111,    0,    0,  163,  164,
  148,  414,  415,  417,  172,  413,    0,  416,  418,    0,
    0,  146,  165,  161,  162,    0,    0,  154,    0,    0,
  110,  138,    0,  103,   38,    0,    0,    0,    0,    0,
    0,    0,    0,    0,   47,    0,   33,    0,    0,    0,
    0,  305,  306,  301,    0,  302,  297,    0,    0,  197,
  186,  102,    0,  100,    0,    0,    0,    0,    0,    0,
    0,   71,    0,   64,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,  223,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,  201,  199,    0,  251,  255,    0,    0,    0,
    0,  377,  378,  380,  381,  383,  384,  386,  387,  367,
    0,  398,    0,  152,  153,    0,    0,  142,  144,    0,
  422,  421,    0,  170,    0,    0,    0,  124,  125,  118,
    0,  120,   86,   39,    0,    0,    0,    0,    0,   52,
   55,    0,  355,    0,   41,    0,    0,    0,    0,   24,
   25,   34,    0,    0,  294,  303,  304,    0,    0,    0,
  212,    0,    0,   99,   68,   69,   66,   67,    0,   70,
  279,  280,    0,    0,  204,    0,  227,  244,  245,    0,
  226,  263,  229,    0,  216,    0,  220,  222,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,  243,
  242,  259,    0,    0,  248,  257,    0,  225,    0,  261,
  260,  252,    0,  253,    0,  221,  203,  202,  400,  399,
    0,    0,  113,    0,  150,    0,  167,    0,  171,  156,
    0,  159,  160,    0,    0,    0,  123,  126,    0,    0,
    0,   49,    0,  412,    0,    0,  356,    0,   43,    0,
    0,    0,    0,    0,    0,  299,    0,  283,  359,    0,
    0,    0,    0,    0,    0,    0,    0,    0,  360,  361,
  362,    0,    0,    0,    0,    0,    0,    0,    0,  336,
  339,  317,  338,    0,    0,  210,    0,    0,    0,    0,
    0,  187,  185,  194,    0,    0,    0,  277,    0,   63,
   65,  228,  264,  218,    0,    0,  249,  375,  374,  234,
  232,  236,    0,    0,    0,    0,    0,  239,    0,  373,
  231,  269,  270,  271,  272,    0,  247,  246,  258,    0,
  262,  365,  366,    0,    0,  149,    0,    0,    0,    0,
    0,    0,  131,  122,   37,   40,    0,    0,  357,   50,
    0,   46,   32,   35,  293,  295,    0,    0,    0,    0,
  345,  346,  347,    0,    0,  309,    0,  351,  403,    0,
  406,  353,  340,  341,  349,  348,  307,  308,  319,    0,
  342,  337,  330,    0,  420,  419,    0,    0,  321,    0,
    0,  213,  209,    0,  189,  193,  190,    0,    0,  188,
    0,    0,    0,  266,  250,  233,    0,  237,  240,  241,
  235,  230,    0,  112,  114,  166,  168,  155,  157,  128,
    0,  132,    0,  358,    0,  298,  300,  344,  343,    0,
  314,    0,    0,  316,  350,    0,  352,    0,  318,    0,
  323,    0,  327,    0,    0,    0,  331,  215,  214,  191,
  192,    0,    0,    0,    0,    0,    0,    0,   57,    0,
   51,    0,    0,  310,  405,  411,  320,    0,    0,  322,
  332,    0,  206,    0,    0,  254,  127,  129,   60,    0,
    0,    0,  315,    0,  328,    0,  208,  238,   56,   58,
  313,  326,    0,  278,  282,
};
#if defined(YYDESTRUCT_CALL) || defined(YYSTYPE_TOSTRING)
static const YYINT yystos[] = {                           0,
  410,  256,  257,  258,  259,  261,  263,  264,  265,  268,
  274,  279,  282,  283,  285,  288,  307,  326,  329,  331,
  332,  339,  340,  341,  357,  358,  359,  360,  364,  376,
  377,  389,  407,   10,  442,  479,  480,  481,  482,  483,
  484,  485,  486,  487,  488,  489,  490,  491,  492,  493,
  494,  495,  540,   10,  407,  408,  411,  412,  407,  438,
  260,  408,  262,  407,  421,  408,  408,  407,  275,  276,
  374,  407,  438,  408,  407,  437,  357,  395,  396,  407,
  408,  416,  439,  416,  408,  275,  407,  407,  407,  421,
  407,  123,  123,  407,  407,  398,  364,  407,   61,  342,
  443,   10,   10,   10,   10,   10,   10,   10,   10,   10,
   10,   10,   10,   10,   10,   10,   10,   10,  284,  411,
  408,  438,  262,  407,  407,  278,  276,  277,  507,  407,
  543,  407,   47,   47,  346,  347,  385,  387,  420,  372,
  464,  514,  407,  327,  328,  407,  422,  330,  423,  123,
   10,  496,  496,  123,  123,  399,  421,  437,  275,  447,
  407,  438,  439,  440,  280,  407,  389,  511,  407,  123,
  123,  464,  408,  408,  407,  408,  464,  322,  348,  349,
  350,  373,  374,  375,  376,  381,  382,  383,  384,  385,
  386,  123,  446,  463,  289,  290,  291,  292,  293,  294,
  343,  344,  513,  515,  517,  520,  526,  527,  531,  407,
  408,  414,  407,  496,  496,  369,  125,  505,  506,  125,
  503,  496,  496,  407,  407,  123,  449,  343,  344,  444,
  542,  407,  408,  431,  537,  333,  263,  265,  421,  510,
  512,  496,  544,  464,  464,  351,  445,  408,   43,   45,
  408,   43,   45,  408,   43,   45,  377,  378,  379,  380,
  438,  408,  408,  407,  408,   43,   45,  407,  407,  419,
  496,  445,  407,  408,  123,  432,  529,  530,  407,  408,
  433,  400,  401,  402,  408,   61,  123,   60,   62,  434,
  470,  532,  535,  407,  408,  123,  436,  533,  519,  521,
  464,  527,  407,  414,  125,  501,  412,   10,   44,  496,
  499,  439,  441,  502,  125,  504,  125,  498,  496,  257,
  283,  286,  287,  345,  123,  438,  450,  452,  123,  541,
  123,  421,  408,  276,  280,  281,  298,  299,  334,  387,
  390,  474,  508,  509,  256,  259,  270,  274,  275,  280,
  282,  296,  297,  298,  299,  300,  301,  302,  304,  315,
  319,  320,  322,  323,  324,  325,  326,  331,  332,  338,
  372,  377,   10,  125,  421,  474,  490,  493,  545,  361,
  407,  408,  408,  408,  408,  408,  408,  408,  408,  463,
  465,  407,  496,  345,  407,   47,  435,  528,  528,  496,
  403,   45,  472,  434,  496,  295,  280,  345,  439,  518,
  522,  518,  414,  441,  500,  363,  424,  496,   10,  125,
  506,  356,  404,  405,  462,  365,  496,  499,  502,  407,
  411,  413,  497,  448,  449,  412,  407,  496,  455,  547,
   10,  545,  538,  512,  431,  408,  407,  438,  335,  408,
  391,  392,  415,  496,   10,  260,  408,  266,  273,  276,
  407,  431,  408,  412,  412,  437,  438,  408,  408,  303,
  305,  306,  308,  309,  310,  314,  316,  397,  416,  266,
  407,  407,  296,  321,  421,  438,  262,  407,  407,  407,
  421,  421,  123,  463,  364,  299,   10,   10,  407,  407,
  496,  499,  432,  516,  435,   47,  535,  536,  434,  533,
  534,  407,  408,  123,  431,  470,  523,  524,  280,  496,
  499,  408,  368,  496,  408,  470,  408,  413,  125,  441,
  496,  496,  499,  496,  499,  450,  451,  464,  257,  349,
  352,  353,  354,  355,  357,  360,  361,  362,  365,  366,
  367,  370,  371,  376,  395,  396,  123,  446,  453,  454,
  458,  459,  468,  473,  546,  125,  256,  263,  269,  271,
  272,   10,  125,  488,  539,  336,  337,  394,  422,  125,
  509,  408,  407,  411,  303,  328,  418,  320,  421,  425,
  425,  425,  305,  311,  312,  318,  376,  425,  317,  320,
  426,  266,  267,  268,  288,  417,  421,  421,  407,  496,
  421,  125,  463,  496,  499,  435,  496,  499,  496,  499,
  496,  472,  431,  523,  125,  441,  123,  472,  408,  424,
  365,  125,  125,  413,  125,  449,  496,  499,  361,  407,
  408,  408,  408,  123,  439,  466,  407,  407,  407,  427,
  407,  428,  408,  408,  284,  438,  462,  462,  459,  460,
  407,  454,  321,  364,  400,   61,  123,  413,  456,  471,
  256,   10,  125,  545,   10,  421,  407,  407,  407,   10,
  437,  437,  393,  408,  418,  425,  407,  425,  425,  425,
  421,  426,  465,  125,  432,  125,  535,  125,  533,  524,
  525,  431,  496,  408,  413,  125,  450,  407,  407,  123,
  466,  467,  469,  462,  462,  387,  478,   10,  125,  499,
  407,  123,  456,  457,  461,  472,  413,   10,   10,  407,
  407,  408,  313,  429,  496,  496,  499,  413,  476,  477,
  424,  467,  499,  125,  408,  496,  459,  457,  499,  125,
  413,  407,  408,  406,  430,  125,  125,  524,  416,  496,
  499,  125,  466,  125,  456,  407,  408,  426,  125,  476,
  469,  461,  407,  475,  407,
};
#endif /* YYDESTRUCT_CALL || YYSTYPE_TOSTRING */
static const YYINT yydgoto[] = {                          1,
  431,   58,  668,  212,  453,   82,  606,  587,  270,  139,
  589,  147,  149,  417,  590,  601,  650,  652,  734,  755,
  515,  276,  281,  290,  397,  297,   76,  326,  312,  164,
  313,   35,  101,  230,  247,  193,  160,  434,  227,  327,
  537,  328,  559,  560,  439,  723,  724,  561,  562,  660,
  725,  425,  390,  141,  391,  711,  712,  563,  713,  516,
  670,  403,  564,  376,  774,  739,  740,  717,   36,   37,
   38,   39,   40,   41,   42,   43,   44,   45,   46,  377,
   48,   49,   50,   51,   52,  152,  433,  318,  428,  415,
  306,  314,  221,  316,  218,  219,  129,  343,  344,  240,
  168,  241,  203,  142,  204,  504,  205,  410,  299,  206,
  300,  411,  517,  518,  701,  207,  208,  398,  277,  278,
  209,  292,  298,  511,  293,  508,  235,  443,  575,   53,
  330,  231,  131,  243,  379,  565,  440,
};
static const YYINT yysindex[] = {                         0,
  422,   85, -275, -296, -191, -123, -294, -254, -176, -137,
  -50, -296, -122, -113,  327, -233, -116, -205, -110, -107,
 -294,    0,    0,    0, -100,  192,  207,  -71,  -67,  -55,
  -12,  -48,  303,    0,   20,  363,  367,  371,  373,  378,
  388,  398,  405,  423,  436,  441,  443,  460,  462,  469,
  472,  486,  217,    0,    0,    0,    0,   17,    0,    0,
  111,    0, -296,    0,    0,    0,    0,  261,  118,  144,
  278,   71,    0,    0,    0,  154,  161,    0,    0,  480,
  524,  365,  212,    0,    0,  180, -171,  273,    0,    0,
  474,  598,  598,  502,  521,  283, -294,    0, -113,    0,
  392,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0, -119,    0,
    0,  414,  296,  317,    0,  302,    0,    0,  585,    0,
  607,  212,  313,  324,    0,    0,  330,  334,  212,  987,
    0,  865,  338,    0,    0,  349,  339,    0,    0,  598,
  598,  -95,  634,  598,  598,  353,    0,  154,  -82,   87,
  480,    0,    0,    0,   51,    0,  431, -149,    0,  598,
    0,    0,    0,    0,  212,  212,    0,    0,    0,  420,
    0,  -28,  -24,  -19,   84,  364,  366,  369,  -18,  370,
  376,  598,  420,    0, -112,    0,    0,   58,   47,  -74,
    0,    0,  212,    0,    0,    0,  865,    0,    0,  382,
    0,    0,  349,  648,    0, -275,    0,  136,    0,    0,
   81,  653,  660,    0,    0,  598,    0,    0,    0,  286,
  668,    0,    0,    0,  674,    0, -294,  393,  526,    0,
    0, 1000,  534,    0,    0,    0, -249,    0,  395,  397,
    0,  399,  402,    0,  404,  410,    0,    0,    0,    0,
    0,    0,    0,    0,    0,  413,  418,    0,    0,    0,
 1290,  406,    0,    0,  598,    0,  -16,  -16,    0,    0,
    0,    0,    0,    0,    0,    0,  598,    0,    0,    7,
  429,    0,    0,    0,    0,  598,  505,    0, -158, -158,
    0,    0,  349,    0,    0,   81,  465,  598,  796,  718,
  477, -255,  482,  136,    0,   81,    0,   86,  438, -275,
  444,    0,    0,    0,  598,    0,    0,    0,  729,    0,
    0,    0,  587,    0,   51,  447,  445, -296,  529,  453,
  117,    0,  598,    0,  859, -179,  -98,  597,  471,   51,
  468, -275, -275, -113, -296,  473,    0,  478, 1289, -200,
  475, -115, -294, -296,  617,  481,  483,  484, -294, -294,
 1178,  530,    0,    0,  599,    0,    0,  887,  889,  494,
  495,    0,    0,    0,    0,    0,    0,    0,    0,    0,
  136,    0,  106,    0,    0,  497,  858,    0,    0,  252,
    0,    0,  429,    0,  124,  156,   36,    0,    0,    0,
  630,    0,    0,    0,  136,  504,  546,    0,  598,    0,
    0,  612,    0,  508,    0,   86,  792,   81,  136,    0,
    0,    0,  136,  136,    0,    0,    0, -184,  212, 1261,
    0,  794,  624,    0,    0,    0,    0,    0,  238,    0,
    0,    0, -151,  913,    0,  512,    0,    0,    0,  514,
    0,    0,    0,   17,    0,  154,    0,    0,  -27, -235,
 -235, -235,  618,  301,  -83, -235,  605,  608,  574,    0,
    0,    0, -294, -294,    0,    0,  531,    0,  264,    0,
    0,    0,  598,    0, -294,    0,    0,    0,    0,    0,
  811, 1290,    0,  136,    0,  497,    0,  136,    0,    0,
  136,    0,    0,  598,    7,   51,    0,    0,   36,  814,
   81,    0,  817,    0,    7,  538,    0,  465,    0,  577,
  822,  824,   86,  825,  438,    0,  136,    0,    0, -236,
  543,  552,  553,  -58,  547,  555,  556,  559,    0,    0,
    0,  568,  571, -216, -255, -255,  240,  576, 1261,    0,
    0,    0,    0,  463,  633,    0,  974, -294,  582,  586,
  588,    0,    0,    0,  984, -113, -113,    0,  604,    0,
    0,    0,    0,    0,  590,  697,    0,    0,    0,    0,
    0,    0, -235,  594, -235, -235, -235,    0, -294,    0,
    0,    0,    0,    0,    0,  608,    0,    0,    0, 1290,
    0,    0,    0,  877,  106,    0,  881,  252,  882,  124,
  152,   51,    0,    0,    0,    0,  598,  613,    0,    0,
   86,    0,    0,    0,    0,    0,  897, -184,  625,  628,
    0,    0,    0,   32, -255,    0, -255,    0,    0,  637,
    0,    0,    0,    0,    0,    0,    0,    0,    0,   80,
    0,    0,    0,  629,    0,    0,  415,    7,    0,   86,
 1027,    0,    0, 1029,    0,    0,    0,  635,  636,    0,
  154,  154,  639,    0,    0,    0,  728,    0,    0,    0,
    0,    0,  136,    0,    0,    0,    0,    0,    0,    0,
  136,    0,   86,    0,  465,    0,    0,    0,    0,   81,
    0,  267,  920,    0,    0,  642,    0,  598,    0,  240,
    0,  417,    0,  267,  931,   86,    0,    0,    0,    0,
    0,  655,  656,  662,  941,  947,  152, -233,    0,  136,
    0,   96,   81,    0,    0,    0,    0,  120,  417,    0,
    0,  670,    0,  671,  608,    0,    0,    0,    0,  955,
   86,   32,    0,  415,    0,  677,    0,    0,    0,    0,
    0,    0,  678,    0,    0,
};
static const YYINT yyrindex[] = {                         0,
  805,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0, -165,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0, 1080,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,   66,    0,    0,  971,    0,    0,    0,    0,
    0,    0, 1085,    0,    0,    0,    0, 1086,    0,    0,
    0,  -90,  -32,    0,    0,    0,    0,    0,    0,    0,
  289,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0, 1088,    0,    4,    0,    0,    0,    0,    0,    0,
    0, 1085,    0,    0,    0,    0,    0,    0, 1085,    0,
    0,   23,    0,    0,    0, 1089,    0,    0,    0,  -32,
  883,    0,  243,  -32,  -32,    0,    0, 1090,    0,    0,
  108,    0,    0,    0,    0,    0,    0, 1092,    0, 1015,
    0,    0,    0,    0, 1085, 1085,    0,    0,    0, -225,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0, 1319,  696,    0,    0,    0,    0,    0,    0,    0,
    0,    0, 1085,    0,    0,    0,   24,    0,    0,    0,
    0,    0,   65,  269,    0,    0,    0,  -86,    0,    0,
    0,  281,  291,    0,    0,  698,    0,    0,    0,    0,
 1094,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,  805,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,  306,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,  657,    0,    0,  325,
    0,    0,    0,    0,    0,  306,  348,    0,    0,    0,
    0,    0, 1089,    0,    0,    0,  739, 1129,  957,    0,
    0,   -2,    0,   -4,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0, -142,    0,    0,  620,    0,    0,
    0,    0, 1092,    0,    0,    0,    0,    0,    0,    0,
    0,    0,  921,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,   72,    0,   73,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
  802,    0,    0,    0,    0,    0,  372,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
  476,    0,    0,    0,   -4,    0,    0, 1200, 1061,    0,
    0,    0,    0,    0,    0,    0,    0,    0,   -4,    0,
    0,    0,   -4,  -79,    0,    0,    0,    0, 1085,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,  132,    0,  137,    0,    0,  138,    0,
    0,    0,    0,    0,    0,    0,    0,  141,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0, 1319,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,   -4,    0,    0,    0,  139,    0,    0,
   -4,    0,    0,  220,   27,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    6,    0,    0,
    0,    0,    0,    0,    0,    0,  -39,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,  721,  721,    0,    0,   30,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,  138,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,  141,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,  306,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,  228,    0,  721,    0,    0,  777,
    0,    0,    0,    0,    0,    0,    0,    0,    0,  280,
    0,    0,    0,    0,    0,    0,    0,  150,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
   10,  143,    0,    0,    0,    0,   12,    0,    0,    0,
    0,    0,  802,    0,    0,    0,    0,    0,    0,    0,
   67,    0,    0,    0,    6,    0,    0,    0,    0,    0,
    0,   49,    0,    0,    0,    0,    0,  518,    0,    0,
    0,    0,    0,  249,    0,    0,    0,    0,    0,    0,
    0,    0,    0,   18,    0,    0,    0,   13,    0,   -4,
    0,  333,    0,    0,    0,    0,    0,  467,    0,    0,
    0,    0,    0,    0,  141,    0,    0,    0,    0,    0,
    0,  983,    0,  986,    0,  268,    0,    0,    0,    0,
    0,    0,    0,    0,    0,
};
#if YYBTYACC
static const YYINT yycindex[] = {                         0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,
};
#endif
static const YYINT yygindex[] = {                         0,
   26,  -49, -309, -134,    0,  -14,    0,  523,    0,    0,
   -3,  659,    0, -468,  199, -545,    0,    0,    0,    0,
 -162, -361,    0, -219, -291,    0,  -93,    1,  -15,    0,
 -262,    0,    0,    0,  922, -366,    0,    0, -283, -385,
    0,    0,    0,  554,    0, -510,  396,    0, -501,    0,
  350,   55, -130,  -84,  510, -497,  425,    0,  379, -192,
    0, -448,    0, -199,    0,  384,    0,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,  685,    0, 1132,
    0,    0,  903,    0,    0,  -92,    0,    0, -206,    0,
    0,  844,    0,    0,    0,  850,    0,    0,  708,    0,
    0,  832,    0,    0,    0,    0,    0,  867,    0,    0,
    0,    0,  649, -541,    0,    0,  964,  896,    0,    0,
    0,    0, -360,    0, -362,    0,    0,    0,    0,    0,
    0,    0,    0,    0, -278,    0,    0,
};
#define YYTABLESIZE 1705
static const YYINT yytable[] = {                         83,
  153,   84,  234,   65,   60,  158,  291,  354,  432,  194,
  275,  311,   73,   96,  249,   48,  250,   90,  252,  275,
  253,  205,   59,  255,  266,  256,  267,  207,   57,  217,
  396,  503,  135,  136,  407,  435,  130,  507,  407,  335,
  226,  354,  342,  414,  510,  407,  646,  172,  296,   48,
  442,  402,  536,  669,  177,  659,   59,  214,  215,  630,
  692,  222,  223,  122,  644,  480,  622,  655,   61,   86,
  130,  404,  320,  558,  182,   61,  628,  242,  304,  700,
  456,  256,  224,  120,  588,  407,  130,  130,  130,  718,
  244,  245,  407,  157,   54,  288,  286,  289,  321,  271,
  422,  322,  323,  163,  505,  718,  288,  286,  289,  287,
   59,  380,   64,  237,  407,  238,  528,  177,  301,  162,
  407,  407,  354,  309,  639,  310,  409,  409,  409,  718,
   48,   55,   56,  319,  275,  370,  205,   59,   63,  309,
  407,  217,  207,  407,  407,  308,  219,  265,  423,  424,
  372,  130,  276,   66,  710,  144,  145,  381,  514,  329,
  324,   78,   79,  309,  239,  530,  307,  458,  413,  287,
  640,   64,  445,  311,  459,  144,  145,  287,  287,  309,
  483,  370,  393,  509,  502,  261,  408,  462,   62,  182,
   59,  407,  558,  329,  400,  758,  256,  224,  409,  409,
  409,   87,  407,  405,  719,  484,  481,  291,  521,  768,
  329,  288,  286,  289,  616,  418,   62,  409,  747,  726,
  762,  427,   59,  634,   69,   70,  533,  535,  457,  526,
  177,   67,  438,  332,  596,  146,  741,  354,  765,  375,
  494,   57,  578,  409,  764,  763,  409,  409,   80,   81,
  454,  636,  707,  695,  342,  697,  217,   64,  626,  699,
  466,  219,  265,  407,  407,  372,   96,  276,   96,   68,
  436,  354,  329,  216,  329,  585,  718,  281,  407,  407,
  407,  407,  409,  409,  409,   74,  674,  161,   81,  275,
  275,   85,  597,   75,  273,  274,   88,  615,  501,   89,
  586,  618,  464,  465,  620,  409,   91,  275,  275,  409,
  309,  288,  286,  289,   92,  130,  130,  130,  130,  130,
  130,  705,  520,   71,  225,  375,  524,  409,  394,   93,
  638,  205,  294,  295,  169,   94,  531,  207,  448,   95,
  532,  534,   96,  275,  479,   57,  127,  128,   80,   81,
  354,   97,  354,  623,  538,  467,   72,  158,   98,  485,
  727,  100,  354,   99,  486,  491,  492,  409,  169,  130,
  130,  613,  102,  324,  407,  407,  103,   57,   57,  248,
  104,  151,  105,  251,  169,  169,  169,  106,  254,  265,
  395,  158,  281,  738,  135,  136,  275,  107,  130,  275,
  610,  335,  409,  409,  354,  354,  329,  108,  325,  401,
   96,  614,   48,   48,  109,  617,  751,  205,  619,   59,
   59,  621,  276,  276,   56,  291,  130,  130,  130,  228,
  229,   34,  110,  130,  130,  282,  283,  284,   80,   81,
  276,  276,  232,  233,  637,  111,  282,  283,  284,  169,
  112,  738,  113,  720,  285,  409,  409,  232,  233,  702,
  257,  258,  259,  260,  279,  280,  409,  409,  409,  114,
  329,  115,  158,  409,  409,  666,  276,  666,  116,  607,
  608,  117,  681,  682,  354,  121,  502,   80,   81,  584,
   59,  611,  430,   56,  737,  118,  539,  329,  329,  329,
  119,  329,  329,  329,  329,  743,  329,  451,  452,  329,
  329,  329,  273,  274,  329,  329,  329,  749,  121,  329,
  329,  329,  123,  666,  124,  329,  133,  409,  645,  276,
  294,  295,  276,  761,  703,  743,  409,  722,  409,  409,
  409,  749,  320,  373,  329,  329,  409,  281,  281,  329,
  125,  282,  283,  284,  656,  126,  329,  329,  232,  233,
  130,  375,  512,  513,  676,  281,  281,  132,  321,  409,
  134,  322,  323,  576,  577,  354,  354,  354,  407,  354,
  354,  354,  354,  140,  354,  667,  143,  354,  354,  354,
  144,  145,  354,  354,  354,  691,  150,  354,  354,  354,
  735,  281,  148,  354,  549,  550,  551,  151,  736,  657,
  658,  594,  595,  169,  169,  169,  169,  169,  169,  407,
  407,  407,  354,  354,  154,  746,  407,  407,  645,  333,
  324,  291,  291,  572,  354,  354,  158,  158,  158,  158,
  158,  158,  672,  155,  409,  409,  409,  760,  409,   42,
   42,  282,  283,  284,  281,  409,  409,  281,  374,  285,
  151,  151,  151,  151,  151,  151,  159,  169,  169,  591,
  592,  288,  286,  289,  598,   36,   36,    2,    3,    4,
    5,  156,    6,   77,    7,    8,    9,   45,   45,   10,
  158,  158,   59,  165,  645,   11,  169,   31,   31,  714,
   12,  715,  166,   13,   14,  167,   15,  170,  169,   16,
  135,  136,  407,  407,  151,  151,  407,  407,  407,  158,
  173,   78,   79,  759,  169,  169,  169,  645,   17,  171,
  354,  174,  169,   80,   81,  663,  175,  663,  441,  409,
  409,  176,  334,  151,  210,  213,  645,   18,  573,  137,
   19,  138,   20,   21,  158,  158,  211,  673,  220,  224,
   22,   23,   24,  236,  121,  121,  121,  121,  121,  121,
  246,  262,  305,  263,  407,  264,  268,  315,   25,   26,
   27,   28,  269,  663,  317,   29,  404,  409,  303,  345,
  329,  686,  346,  688,  689,  690,  331,   30,   31,  406,
  333,  334,  382,  347,  383,  419,  384,  348,  349,  385,
   32,  386,  392,  350,  665,  351,  665,  387,  121,  121,
  388,  430,   56,  430,   56,  389,  664,  416,   33,  352,
  353,  354,  355,  356,  357,  358,  285,  359,  407,  602,
  603,  604,  420,  354,  225,  216,  426,  121,  360,  237,
  437,  447,  361,  362,  446,  363,  364,  365,  366,  367,
  450,  605,  665,  449,  368,  369,  409,  339,  455,  430,
   56,  370,  460,  409,  409,  463,  334,  461,  487,  567,
  468,  482,  407,  407,  407,  469,  568,  488,  671,  489,
  490,  346,  569,  495,  570,  571,  497,  496,  498,  404,
  499,  500,  347,  395,  506,  371,  348,  349,   15,  519,
  372,  522,  350,  523,  351,  527,  529,  407,  566,  582,
  583,  599,  593,  341,  407,  407,  407,  600,  352,  353,
  354,  355,  356,  357,  358,  612,  359,  609,  625,  627,
   64,  631,  407,  407,  407,  629,  632,  360,  633,  635,
  641,  361,  362,  647,  363,  364,  365,  366,  367,  642,
  643,  648,  649,  368,  369,  651,  339,  334,  334,  334,
  370,  334,  334,  334,  334,  653,  334,  354,  654,  334,
  334,  334,  661,  675,  334,  334,  334,  346,  677,  334,
  334,  333,  678,  680,  679,  334,  683,  684,  347,  585,
  687,  694,  348,  349,  371,  696,  698,  407,  350,  372,
  351,  282,  283,  284,  334,  334,  410,  410,  410,  525,
  704,  706,  341,  716,  352,  353,  354,  355,  356,  357,
  358,  708,  359,  404,  709,  721,  728,  580,  729,   64,
  733,  730,  731,  360,  744,  407,  732,  361,  362,  745,
  363,  364,  365,  366,  367,  750,  407,  407,  407,  368,
  369,  752,  339,  753,  407,  756,  370,  754,  354,  354,
  354,  757,  354,  354,  354,  354,  766,  354,  767,  769,
  354,  354,  354,  773,  775,  354,  354,  354,  195,   72,
  354,  354,  354,  198,  363,  175,  354,   78,  182,   29,
  371,  101,  370,  211,  407,  372,   48,  312,  685,  192,
  325,  579,  662,  772,  272,  354,  354,  748,  341,  693,
  407,  407,  407,  409,  404,  404,  404,  574,  404,  404,
  404,  404,   47,  404,  742,   64,  404,  404,  404,  407,
  771,  404,  404,  404,  770,  378,  404,  404,  404,  409,
  409,  409,  404,  195,  196,  197,  198,  199,  200,  429,
  421,  581,  407,  407,  444,  407,  412,  624,  407,  407,
  302,  404,  404,  399,  409,  409,  409,  409,    0,    0,
  407,  407,  409,  409,  409,  409,  409,  409,  407,  407,
  407,    0,  335,  336,    0,    0,    0,    0,    0,    0,
  407,  407,    0,  407,  407,    0,    0,  201,  202,    0,
  337,  338,    0,  410,    0,    0,  407,    0,  407,  407,
    0,    0,    0,    0,    0,    0,    0,  407,    0,    0,
  407,  407,  407,    0,    0,    0,    0,    0,    0,  410,
    0,    0,  410,  410,    0,    0,  339,  407,  407,  407,
    0,  407,    0,  407,  407,  407,  407,  407,  407,  411,
  411,  411,    0,  407,  407,  407,  407,  407,  407,  407,
    0,    0,  407,    0,    0,    0,    0,  410,  410,  335,
  336,    0,  407,  407,  407,    0,    0,    0,    0,  407,
  407,    0,    0,    0,  407,  407,    0,  337,  338,  340,
  493,  410,  341,    0,  410,  410,  410,  407,  178,    0,
  407,    0,  407,  407,    0,    0,    0,  407,    0,    0,
    0,  410,  410,  410,  408,  410,    0,    0,    0,  410,
  410,  410,  410,  339,  179,  180,  181,  410,  410,  410,
  410,  410,  410,  407,    0,    0,  407,  407,  407,    0,
    0,    0,    0,    0,    0,    0,  410,  410,  410,  182,
  183,  184,  185,  410,  410,    0,    0,  186,  187,  188,
  189,  190,  191,    0,    0,    0,    0,    0,    0,    0,
    0,  407,  407,  557,    0,  407,  340,    0,    0,  341,
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,  407,    0,    0,  407,  407,    0,    0,  407,  407,
  407,  407,    0,    0,  407,  407,    0,    0,    0,    0,
    0,    0,    0,    0,    0,  407,  407,  407,    0,  407,
    0,    0,    0,  407,  407,  407,  407,    0,    0,    0,
    0,  407,  407,  407,  407,  407,  407,    0,    0,    0,
  407,    0,    0,    0,    0,    0,  411,    0,    0,    0,
  407,  407,  407,    0,    0,    0,    0,  407,  407,    0,
    0,    0,    0,  407,    0,    0,  407,  407,  407,    0,
    0,    0,  411,    0,    0,  411,  411,    0,    0,    0,
    0,    0,    0,    0,    0,    0,    0,  407,    0,  178,
    0,  407,  407,  407,  407,    0,    0,    0,    0,  407,
  407,  407,  407,  407,  407,    0,    0,  539,    0,    0,
    0,  411,    0,    0,    0,  179,  180,  181,  407,  407,
  407,    0,    0,    0,    0,  407,  407,    0,    0,    0,
    0,    0,    0,    0,  411,    0,    0,  411,  411,  411,
  182,  183,  184,  185,    0,    0,    0,    0,  186,  187,
  188,  189,  190,  191,    0,    0,    0,    0,  411,    0,
    0,    0,  411,  411,  411,  411,    0,    0,    0,    0,
  411,  411,  411,  411,  411,  411,    0,    0,    0,    0,
    0,  470,    0,  471,  472,    0,  473,  474,  475,  411,
  411,  411,  476,    0,  477,    0,  411,  411,  179,  540,
  181,  178,  541,  542,  543,  544,    0,  545,    0,    0,
  546,  547,  548,    0,    0,  549,  550,  551,    0,    0,
  552,  553,    0,    0,    0,    0,  554,  179,  180,  181,
  407,    0,    0,    0,    0,    0,    0,    0,    0,    0,
    0,    0,    0,    0,    0,  555,  556,    0,    0,    0,
    0,    0,  182,  183,  184,  185,  407,  407,  407,    0,
  186,  187,  188,  189,  190,  191,    0,    0,    0,    0,
    0,    0,    0,   78,   79,  478,    0,    0,    0,    0,
    0,  407,  407,  407,  407,    0,    0,    0,    0,  407,
  407,  407,  407,  407,  407,
};
static const YYINT yycheck[] = {                         15,
   93,   16,  165,    7,    4,   99,  199,   10,  318,  140,
  123,  218,   12,   10,   43,   10,   45,   21,   43,   10,
   45,   10,   10,   43,   43,   45,   45,   10,    3,  125,
   47,  393,   10,   10,  125,  319,   10,  400,  125,   10,
  123,   44,  242,  306,  405,  125,  544,  132,  123,   44,
  329,   45,  438,  564,  139,  557,   44,  150,  151,  528,
  606,  154,  155,   63,  123,  266,  515,  284,  260,  275,
   44,  291,  257,  440,   10,   10,  525,  170,  213,  621,
  260,   10,   10,   58,  320,  125,   60,   61,   62,   10,
  175,  176,  125,   97,   10,   60,   61,   62,  283,  192,
  356,  286,  287,  119,  396,   10,   60,   61,   62,  275,
  407,  361,  407,  263,  257,  265,  426,   10,  203,  119,
  125,  280,  125,   44,  361,  218,   60,   61,   62,   10,
  125,  407,  408,  226,  125,  361,  125,  125,  262,   44,
  283,   10,  125,  286,  287,   10,   10,   10,  404,  405,
   10,  125,   10,  408,  123,  327,  328,  407,  123,   10,
  345,  395,  396,   44,  168,  428,  216,  266,  303,  123,
  407,  407,  335,  125,  273,  327,  328,  343,  344,   44,
  296,  407,  275,  403,  391,  185,  345,  350,  123,  125,
  407,  125,  559,   44,  287,  737,  125,  125,   60,   61,
   62,  407,  345,  296,  125,  321,  407,  400,  415,  755,
   61,   60,   61,   62,  506,  308,  408,  257,  720,  668,
  125,  314,  407,  533,  275,  276,  433,  434,  408,  422,
  123,  408,  325,  237,  318,  407,  705,   10,  749,  243,
  371,  216,  394,  283,  125,  743,  286,  287,  407,  408,
  343,  535,  638,  615,  454,  618,  125,  407,  521,  620,
  354,  125,  125,  125,  407,  125,  263,  125,  265,  407,
  320,   44,  123,  369,  125,  303,   10,   10,  369,   60,
   61,   62,  369,  299,  300,  408,  565,  407,  408,  280,
  281,  408,  376,  407,  407,  408,  407,  504,  391,  407,
  328,  508,  352,  353,  511,  345,  407,  298,  299,   61,
   44,   60,   61,   62,  123,  289,  290,  291,  292,  293,
  294,  631,  415,  374,  407,  329,  419,  407,  345,  123,
  537,  320,  407,  408,   10,  407,  429,  320,  338,  407,
  433,  434,  398,  334,  359,  320,  276,  277,  407,  408,
  123,  364,  125,  516,  439,  355,  407,   10,  407,  363,
  670,  342,  365,   61,  364,  369,  370,  407,   44,  343,
  344,  502,   10,  125,  407,  408,   10,  352,  353,  408,
   10,   10,   10,  408,   60,   61,   62,   10,  408,  408,
  407,   44,  125,  703,  372,  372,  387,   10,  372,  390,
  493,  372,  407,  408,  407,  408,  257,   10,  123,  403,
  407,  504,  407,  408,   10,  508,  726,  406,  511,  407,
  408,  514,  280,  281,  408,  618,  400,  401,  402,  343,
  344,   10,   10,  407,  408,  400,  401,  402,  407,  408,
  298,  299,  407,  408,  537,   10,  400,  401,  402,  125,
   10,  761,   10,  660,  408,  407,  408,  407,  408,  622,
  377,  378,  379,  380,  407,  408,  400,  401,  402,   10,
  321,   10,  125,  407,  408,   61,  334,   61,   10,  483,
  484,   10,  576,  577,  257,   10,  693,  407,  408,  464,
  407,  495,  407,  408,  701,   10,  257,  348,  349,  350,
  284,  352,  353,  354,  355,  712,  357,  391,  392,  360,
  361,  362,  407,  408,  365,  366,  367,  724,  408,  370,
  371,  372,  262,   61,  407,  376,   47,   61,  544,  387,
  407,  408,  390,  740,  627,  742,  257,  123,  400,  401,
  402,  748,  257,   10,  395,  396,  408,  280,  281,  400,
  407,  400,  401,  402,  554,  278,  407,  408,  407,  408,
  407,  565,  407,  408,  568,  298,  299,  407,  283,  321,
   47,  286,  287,  336,  337,  348,  349,  350,   61,  352,
  353,  354,  355,  372,  357,  123,  407,  360,  361,  362,
  327,  328,  365,  366,  367,  599,  123,  370,  371,  372,
  693,  334,  330,  376,  365,  366,  367,   10,  701,  555,
  556,  311,  312,  289,  290,  291,  292,  293,  294,  400,
  401,  402,  395,  396,  123,  718,  407,  408,  644,   10,
  345,  343,  344,   10,  407,  408,  289,  290,  291,  292,
  293,  294,   10,  123,  365,  366,  367,  740,  400,  407,
  408,  400,  401,  402,  387,  407,  408,  390,  125,  408,
  289,  290,  291,  292,  293,  294,  275,  343,  344,  471,
  472,   60,   61,   62,  476,  407,  408,  256,  257,  258,
  259,  399,  261,  357,  263,  264,  265,  407,  408,  268,
  343,  344,  407,  280,  710,  274,  372,  407,  408,  645,
  279,  647,  407,  282,  283,  389,  285,  123,  407,  288,
  346,  347,  407,  408,  343,  344,   60,   61,   62,  372,
  408,  395,  396,  738,  400,  401,  402,  743,  307,  123,
   10,  408,  408,  407,  408,  321,  407,  321,   10,  407,
  408,  408,  123,  372,  407,  407,  762,  326,  125,  385,
  329,  387,  331,  332,  407,  408,  408,  125,  125,  407,
  339,  340,  341,  333,  289,  290,  291,  292,  293,  294,
  351,  408,  125,  408,  257,  407,  407,  125,  357,  358,
  359,  360,  407,  321,  125,  364,   10,  321,  407,  256,
  123,  593,  259,  595,  596,  597,  123,  376,  377,  295,
  408,  276,  408,  270,  408,   10,  408,  274,  275,  408,
  389,  408,  407,  280,  400,  282,  400,  408,  343,  344,
  408,  407,  408,  407,  408,  408,  364,  363,  407,  296,
  297,  298,  299,  300,  301,  302,  408,  304,  321,  266,
  267,  268,  125,  123,  407,  369,  365,  372,  315,  263,
  407,  407,  319,  320,  408,  322,  323,  324,  325,  326,
  408,  288,  400,  335,  331,  332,  400,  334,   10,  407,
  408,  338,  276,  407,  408,  408,  257,  407,  262,  256,
  408,  407,  365,  366,  367,  408,  263,  407,  256,  407,
  407,  259,  269,  364,  271,  272,   10,  299,   10,  123,
  407,  407,  270,  407,   47,  372,  274,  275,  285,  280,
  377,  408,  280,  368,  282,  408,  125,  400,  125,  408,
  407,  317,  305,  390,  407,  408,  125,  320,  296,  297,
  298,  299,  300,  301,  302,  125,  304,  407,  125,  123,
  407,  365,   60,   61,   62,  408,  125,  315,  125,  125,
  408,  319,  320,  407,  322,  323,  324,  325,  326,  408,
  408,  407,  407,  331,  332,  407,  334,  348,  349,  350,
  338,  352,  353,  354,  355,  408,  357,  257,  408,  360,
  361,  362,  407,   10,  365,  366,  367,  259,  407,  370,
  371,  372,  407,   10,  407,  376,  393,  408,  270,  303,
  407,  125,  274,  275,  372,  125,  125,  125,  280,  377,
  282,  400,  401,  402,  395,  396,   60,   61,   62,  408,
  408,  125,  390,  387,  296,  297,  298,  299,  300,  301,
  302,  407,  304,  257,  407,  407,   10,  125,   10,  407,
  313,  407,  407,  315,  125,  125,  408,  319,  320,  408,
  322,  323,  324,  325,  326,  125,  400,  401,  402,  331,
  332,  407,  334,  408,  408,  125,  338,  406,  348,  349,
  350,  125,  352,  353,  354,  355,  407,  357,  408,  125,
  360,  361,  362,  407,  407,  365,  366,  367,  284,   10,
  370,  371,  372,  123,   10,   10,  376,   10,   10,   10,
  372,   10,  407,   10,  407,  377,  368,  125,  586,  123,
  125,  453,  559,  764,  193,  395,  396,  722,  390,  610,
   60,   61,   62,  322,  348,  349,  350,  443,  352,  353,
  354,  355,    1,  357,  710,  407,  360,  361,  362,  257,
  762,  365,  366,  367,  761,  243,  370,  371,  372,  348,
  349,  350,  376,  289,  290,  291,  292,  293,  294,  316,
  311,  454,  280,  281,  333,  283,  300,  519,  286,  287,
  207,  395,  396,  278,  373,  374,  375,  376,   -1,   -1,
  298,  299,  381,  382,  383,  384,  385,  386,   60,   61,
   62,   -1,  280,  281,   -1,   -1,   -1,   -1,   -1,   -1,
  280,  281,   -1,  321,  322,   -1,   -1,  343,  344,   -1,
  298,  299,   -1,  257,   -1,   -1,  334,   -1,  298,  299,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,  345,   -1,   -1,
  348,  349,  350,   -1,   -1,   -1,   -1,   -1,   -1,  283,
   -1,   -1,  286,  287,   -1,   -1,  334,  365,  366,  367,
   -1,  369,   -1,  125,  334,  373,  374,  375,  376,   60,
   61,   62,   -1,  381,  382,  383,  384,  385,  386,  387,
   -1,   -1,  390,   -1,   -1,   -1,   -1,  321,  322,  280,
  281,   -1,  400,  401,  402,   -1,   -1,   -1,   -1,  407,
  408,   -1,   -1,   -1,  280,  281,   -1,  298,  299,  387,
  123,  345,  390,   -1,  348,  349,  350,  387,  322,   -1,
  390,   -1,  298,  299,   -1,   -1,   -1,  257,   -1,   -1,
   -1,  365,  366,  367,  125,  369,   -1,   -1,   -1,  373,
  374,  375,  376,  334,  348,  349,  350,  381,  382,  383,
  384,  385,  386,  283,   -1,   -1,  286,  287,  334,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,  400,  401,  402,  373,
  374,  375,  376,  407,  408,   -1,   -1,  381,  382,  383,
  384,  385,  386,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,  321,  322,  123,   -1,  257,  387,   -1,   -1,  390,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,  387,   -1,   -1,  390,  345,   -1,   -1,  348,  349,
  350,  283,   -1,   -1,  286,  287,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,  365,  366,  367,   -1,  369,
   -1,   -1,   -1,  373,  374,  375,  376,   -1,   -1,   -1,
   -1,  381,  382,  383,  384,  385,  386,   -1,   -1,   -1,
  322,   -1,   -1,   -1,   -1,   -1,  257,   -1,   -1,   -1,
  400,  401,  402,   -1,   -1,   -1,   -1,  407,  408,   -1,
   -1,   -1,   -1,  345,   -1,   -1,  348,  349,  350,   -1,
   -1,   -1,  283,   -1,   -1,  286,  287,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,  369,   -1,  322,
   -1,  373,  374,  375,  376,   -1,   -1,   -1,   -1,  381,
  382,  383,  384,  385,  386,   -1,   -1,  257,   -1,   -1,
   -1,  322,   -1,   -1,   -1,  348,  349,  350,  400,  401,
  402,   -1,   -1,   -1,   -1,  407,  408,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,  345,   -1,   -1,  348,  349,  350,
  373,  374,  375,  376,   -1,   -1,   -1,   -1,  381,  382,
  383,  384,  385,  386,   -1,   -1,   -1,   -1,  369,   -1,
   -1,   -1,  373,  374,  375,  376,   -1,   -1,   -1,   -1,
  381,  382,  383,  384,  385,  386,   -1,   -1,   -1,   -1,
   -1,  303,   -1,  305,  306,   -1,  308,  309,  310,  400,
  401,  402,  314,   -1,  316,   -1,  407,  408,  348,  349,
  350,  322,  352,  353,  354,  355,   -1,  357,   -1,   -1,
  360,  361,  362,   -1,   -1,  365,  366,  367,   -1,   -1,
  370,  371,   -1,   -1,   -1,   -1,  376,  348,  349,  350,
  322,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,  395,  396,   -1,   -1,   -1,
   -1,   -1,  373,  374,  375,  376,  348,  349,  350,   -1,
  381,  382,  383,  384,  385,  386,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,  395,  396,  397,   -1,   -1,   -1,   -1,
   -1,  373,  374,  375,  376,   -1,   -1,   -1,   -1,  381,
  382,  383,  384,  385,  386,
};
#if YYBTYACC
static const YYINT yyctable[] = {                        -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,   -1,
   -1,   -1,   -1,   -1,
};
#endif
#define YYFINAL 1
#ifndef YYDEBUG
#define YYDEBUG 0
#endif
#define YYMAXTOKEN 408
#define YYUNDFTOKEN 548
#define YYTRANSLATE(a) ((a) > YYMAXTOKEN ? YYUNDFTOKEN : (a))
#if YYDEBUG
#ifndef NULL
#define NULL (void*)0
#endif
static const char *const yyname[] = {

"$end",NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,"'\\n'",NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,"'+'","','","'-'",
NULL,"'/'",NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,"'<'",
"'='","'>'",NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
"'{'",NULL,"'}'",NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,NULL,
NULL,NULL,NULL,NULL,NULL,NULL,"error","AS","ROUTERID","HOLDTIME","YMIN",
"LISTEN","ON","FIBUPDATE","FIBPRIORITY","RTABLE","NONE","UNICAST","VPN","RD",
"EXPORT","EXPORTTRGT","IMPORTTRGT","DEFAULTROUTE","RDE","RIB","EVALUATE",
"IGNORE","COMPARE","RTR","PORT","MINVERSION","STALETIME","GROUP","NEIGHBOR",
"NETWORK","EBGP","IBGP","FLOWSPEC","PROTO","FLAGS","FRAGMENT","TOS","LENGTH",
"ICMPTYPE","CODE","LOCALAS","REMOTEAS","DESCR","LOCALADDR","MULTIHOP","PASSIVE",
"MAXPREFIX","RESTART","ANNOUNCE","REFRESH","AS4BYTE","CONNECTRETRY","ENHANCED",
"ADDPATH","EXTENDED","SEND","RECV","PLUS","POLICY","ROLE","GRACEFUL",
"NOTIFICATION","MESSAGE","DEMOTE","ENFORCE","NEIGHBORAS","ASOVERRIDE",
"REFLECTOR","DEPEND","DOWN","DUMP","IN","OUT","SOCKET","RESTRICTED","LOG",
"TRANSPARENT","FILTERED","TCP","MD5SIG","PASSWORD","KEY","TTLSECURITY","ALLOW",
"DENY","MATCH","QUICK","FROM","TO","ANY","CONNECTED","STATIC","COMMUNITY",
"EXTCOMMUNITY","LARGECOMMUNITY","DELETE","MAXCOMMUNITIES","MAXEXTCOMMUNITIES",
"MAXLARGECOMMUNITIES","PREFIX","PREFIXLEN","PREFIXSET","ASPASET","ROASET",
"ORIGINSET","OVS","AVS","EXPIRES","ASSET","SOURCEAS","TRANSITAS","PEERAS",
"PROVIDERAS","CUSTOMERAS","MAXASLEN","MAXASSEQ","SET","LOCALPREF","MED",
"METRIC","NEXTHOP","REJECT","BLACKHOLE","NOMODIFY","SELF","PREPEND_SELF",
"PREPEND_PEER","PFTABLE","WEIGHT","RTLABEL","ORIGIN","PRIORITY","ERROR",
"INCLUDE","IPSEC","ESP","AH","SPI","IKE","IPV4","IPV6","EVPN","QUALIFY","VIA",
"NE","LE","GE","XRANGE","LONGER","MAXLEN","MAX","STRING","NUMBER","$accept",
"grammar","asnumber","as4number","as4number_any","optnumber","espah","af",
"safi","restart","origincode","nettype","yesno","inout","restricted","expires",
"yesnoenforce","enforce","validity","aspa_validity","addpathextra","addpathmax",
"port","proto_item","tos","length","flag","icmptype","string","address",
"prefix","addrspec","prefixset_item","action","quick","direction","delete",
"community","filter_rib_h","filter_rib_l","filter_rib","filter_peer",
"filter_peer_l","filter_peer_h","filter_match","filter_elm","filter_match_h",
"filter_as","filter_as_l","filter_as_h","filter_as_t","filter_as_t_l",
"filter_as_l_h","prefixlenop","filter_set_opt","filter_set","filter_set_l",
"filter_prefix","filter_prefix_l","filter_prefix_h","filter_prefix_m","unaryop",
"equalityop","binaryop","filter_as_type","authconf","encspec","aspa_tas",
"aspa_tas_l","opt_priority","varset","include","as_set","prefixset","roa_set",
"aspa_set","origin_set","rtr","rib","network","flowspec","mrtdump","conf_main",
"l3vpn","neighbor","group","filterrule","optnl","as_set_l","$$1","comma",
"prefixset_l","$$2","roa_set_l","$$3","$$4","aspa_set_l","aspa_elm","$$5",
"rtropt_l","rtropt","ribopts","$$6","fibupdate","flow_rules","$$7","proto",
"proto_list","from","ipportspec","$$8","to","$$9","ipspec","portspec",
"port_item","port_list","flow_rules_l","flowrule","flags","$$10","$$11",
"icmpspec","lengthspec","icmp_item","icmp_list","length_item","length_list",
"$$12","l3vpnopts_l","l3vpnopts","$$13","peeropts_h","$$14","$$15",
"groupopts_l","peeropts","peeropts_l","$$16","illegal-symbol",
};
static const char *const yyrule[] = {
"$accept : grammar",
"grammar :",
"grammar : grammar '\\n'",
"grammar : grammar varset '\\n'",
"grammar : grammar include '\\n'",
"grammar : grammar as_set '\\n'",
"grammar : grammar prefixset '\\n'",
"grammar : grammar roa_set '\\n'",
"grammar : grammar aspa_set '\\n'",
"grammar : grammar origin_set '\\n'",
"grammar : grammar rtr '\\n'",
"grammar : grammar rib '\\n'",
"grammar : grammar network '\\n'",
"grammar : grammar flowspec '\\n'",
"grammar : grammar mrtdump '\\n'",
"grammar : grammar conf_main '\\n'",
"grammar : grammar l3vpn '\\n'",
"grammar : grammar neighbor '\\n'",
"grammar : grammar group '\\n'",
"grammar : grammar filterrule '\\n'",
"grammar : grammar error '\\n'",
"asnumber : NUMBER",
"as4number : STRING",
"as4number : asnumber",
"as4number_any : STRING",
"as4number_any : asnumber",
"string : string STRING",
"string : STRING",
"yesno : STRING",
"varset : STRING '=' string",
"include : INCLUDE STRING",
"$$1 :",
"as_set : ASSET STRING '{' optnl $$1 as_set_l optnl '}'",
"as_set : ASSET STRING '{' optnl '}'",
"as_set_l : as4number_any",
"as_set_l : as_set_l comma as4number_any",
"$$2 :",
"prefixset : PREFIXSET STRING '{' optnl $$2 prefixset_l optnl '}'",
"prefixset : PREFIXSET STRING '{' optnl '}'",
"prefixset_l : prefixset_item",
"prefixset_l : prefixset_l comma prefixset_item",
"prefixset_item : prefix prefixlenop",
"$$3 :",
"roa_set : ROASET '{' optnl $$3 roa_set_l optnl '}'",
"roa_set : ROASET '{' optnl '}'",
"$$4 :",
"origin_set : ORIGINSET STRING '{' optnl $$4 roa_set_l optnl '}'",
"origin_set : ORIGINSET STRING '{' optnl '}'",
"expires :",
"expires : EXPIRES NUMBER",
"roa_set_l : prefixset_item SOURCEAS as4number_any expires",
"roa_set_l : roa_set_l comma prefixset_item SOURCEAS as4number_any expires",
"aspa_set : ASPASET '{' optnl aspa_set_l optnl '}'",
"aspa_set : ASPASET '{' optnl '}'",
"aspa_set_l : aspa_elm",
"aspa_set_l : aspa_set_l comma aspa_elm",
"aspa_elm : CUSTOMERAS as4number expires PROVIDERAS '{' optnl aspa_tas_l optnl '}'",
"aspa_tas_l : aspa_tas",
"aspa_tas_l : aspa_tas_l comma aspa_tas",
"aspa_tas : as4number_any",
"aspa_tas : as4number_any af",
"rtr : RTR address",
"$$5 :",
"rtr : RTR address $$5 '{' optnl rtropt_l optnl '}'",
"rtropt_l : rtropt",
"rtropt_l : rtropt_l optnl rtropt",
"rtropt : DESCR STRING",
"rtropt : LOCALADDR address",
"rtropt : PORT port",
"rtropt : MINVERSION NUMBER",
"rtropt : PRIORITY NUMBER",
"rtropt : authconf",
"conf_main : AS as4number",
"conf_main : AS as4number asnumber",
"conf_main : ROUTERID address",
"conf_main : HOLDTIME NUMBER",
"conf_main : HOLDTIME YMIN NUMBER",
"conf_main : STALETIME NUMBER",
"conf_main : LISTEN ON address",
"conf_main : LISTEN ON address PORT port",
"conf_main : FIBPRIORITY NUMBER",
"conf_main : FIBUPDATE yesno",
"conf_main : TRANSPARENT yesno",
"conf_main : REJECT ASSET yesno",
"conf_main : LOG STRING",
"conf_main : DUMP STRING STRING optnumber",
"conf_main : DUMP RIB STRING STRING STRING optnumber",
"conf_main : RDE STRING EVALUATE",
"conf_main : RDE STRING IGNORE",
"conf_main : RDE MED COMPARE STRING",
"conf_main : RDE EVALUATE STRING",
"conf_main : RDE RIB STRING INCLUDE FILTERED",
"conf_main : NEXTHOP QUALIFY VIA STRING",
"conf_main : RTABLE NUMBER",
"conf_main : CONNECTRETRY NUMBER",
"conf_main : SOCKET STRING restricted",
"$$6 :",
"rib : RDE RIB STRING $$6 ribopts",
"ribopts : fibupdate",
"ribopts : RTABLE NUMBER fibupdate",
"ribopts : yesno EVALUATE",
"fibupdate :",
"fibupdate : FIBUPDATE yesno",
"mrtdump : DUMP STRING inout STRING optnumber",
"network : NETWORK prefix filter_set",
"network : NETWORK PREFIXSET STRING filter_set",
"network : NETWORK af RTLABEL STRING filter_set",
"network : NETWORK af PRIORITY NUMBER filter_set",
"network : NETWORK af nettype filter_set",
"$$7 :",
"flowspec : FLOWSPEC af $$7 flow_rules filter_set",
"proto : PROTO proto_item",
"proto : PROTO '{' optnl proto_list optnl '}'",
"proto_list : proto_item",
"proto_list : proto_list comma proto_item",
"proto_item : STRING",
"proto_item : NUMBER",
"$$8 :",
"from : FROM $$8 ipportspec",
"$$9 :",
"to : TO $$9 ipportspec",
"ipportspec : ipspec",
"ipportspec : ipspec PORT portspec",
"ipportspec : PORT portspec",
"ipspec : ANY",
"ipspec : prefix",
"portspec : port_item",
"portspec : '{' optnl port_list optnl '}'",
"port_list : port_item",
"port_list : port_list comma port_item",
"port_item : port",
"port_item : unaryop port",
"port_item : port binaryop port",
"port : NUMBER",
"port : STRING",
"flow_rules :",
"flow_rules : flow_rules_l",
"flow_rules_l : flowrule",
"flow_rules_l : flow_rules_l flowrule",
"flowrule : from",
"flowrule : to",
"$$10 :",
"flowrule : FLAGS $$10 flags",
"$$11 :",
"flowrule : FRAGMENT $$11 flags",
"flowrule : icmpspec",
"flowrule : LENGTH lengthspec",
"flowrule : proto",
"flowrule : TOS tos",
"flags : flag '/' flag",
"flags : '/' flag",
"flags : flag",
"flags : ANY",
"flag : STRING",
"icmpspec : ICMPTYPE icmp_item",
"icmpspec : ICMPTYPE '{' optnl icmp_list optnl '}'",
"icmp_list : icmp_item",
"icmp_list : icmp_list comma icmp_item",
"icmp_item : icmptype",
"icmp_item : icmptype CODE STRING",
"icmp_item : icmptype CODE NUMBER",
"icmptype : STRING",
"icmptype : NUMBER",
"tos : STRING",
"tos : NUMBER",
"lengthspec : length_item",
"lengthspec : '{' optnl length_list optnl '}'",
"length_list : length_item",
"length_list : length_list comma length_item",
"length_item : length",
"length_item : unaryop length",
"length_item : length binaryop length",
"length : NUMBER",
"inout : IN",
"inout : OUT",
"restricted :",
"restricted : RESTRICTED",
"address : STRING",
"prefix : STRING '/' NUMBER",
"prefix : NUMBER '/' NUMBER",
"addrspec : address",
"addrspec : prefix",
"optnumber :",
"optnumber : NUMBER",
"$$12 :",
"l3vpn : VPN STRING ON STRING $$12 '{' l3vpnopts_l '}'",
"l3vpnopts_l :",
"l3vpnopts_l : l3vpnopts_l '\\n'",
"l3vpnopts_l : l3vpnopts_l l3vpnopts '\\n'",
"l3vpnopts_l : l3vpnopts_l error '\\n'",
"l3vpnopts : RD STRING",
"l3vpnopts : EXPORTTRGT STRING STRING",
"l3vpnopts : IMPORTTRGT STRING STRING",
"l3vpnopts : FIBUPDATE yesno",
"l3vpnopts : network",
"$$13 :",
"$$14 :",
"neighbor : $$13 NEIGHBOR addrspec $$14 peeropts_h",
"$$15 :",
"group : GROUP string $$15 '{' groupopts_l '}'",
"groupopts_l :",
"groupopts_l : groupopts_l '\\n'",
"groupopts_l : groupopts_l peeropts '\\n'",
"groupopts_l : groupopts_l neighbor '\\n'",
"groupopts_l : groupopts_l error '\\n'",
"addpathextra :",
"addpathextra : PLUS NUMBER",
"addpathmax :",
"addpathmax : MAX NUMBER",
"peeropts_h : '{' '\\n' peeropts_l '}'",
"peeropts_h : '{' peeropts '}'",
"peeropts_h :",
"peeropts_l :",
"peeropts_l : peeropts_l '\\n'",
"peeropts_l : peeropts_l peeropts '\\n'",
"peeropts_l : peeropts_l error '\\n'",
"peeropts : REMOTEAS as4number",
"peeropts : LOCALAS as4number",
"peeropts : LOCALAS as4number asnumber",
"peeropts : DESCR string",
"peeropts : LOCALADDR address",
"peeropts : yesno LOCALADDR",
"peeropts : MULTIHOP NUMBER",
"peeropts : PASSIVE",
"peeropts : DOWN",
"peeropts : DOWN STRING",
"peeropts : RIB STRING",
"peeropts : HOLDTIME NUMBER",
"peeropts : HOLDTIME YMIN NUMBER",
"peeropts : STALETIME NUMBER",
"peeropts : ANNOUNCE af safi enforce",
"peeropts : ANNOUNCE EVPN enforce",
"peeropts : ANNOUNCE REFRESH yesnoenforce",
"peeropts : ANNOUNCE ENHANCED REFRESH yesnoenforce",
"peeropts : ANNOUNCE RESTART yesnoenforce",
"peeropts : ANNOUNCE GRACEFUL NOTIFICATION yesno",
"peeropts : ANNOUNCE AS4BYTE yesnoenforce",
"peeropts : ANNOUNCE ADDPATH RECV yesnoenforce",
"peeropts : ANNOUNCE ADDPATH SEND STRING addpathextra addpathmax enforce",
"peeropts : ANNOUNCE POLICY yesnoenforce",
"peeropts : ANNOUNCE EXTENDED MESSAGE yesnoenforce",
"peeropts : ANNOUNCE EXTENDED NEXTHOP yesnoenforce",
"peeropts : ROLE STRING",
"peeropts : ROLE NONE",
"peeropts : EXPORT NONE",
"peeropts : EXPORT DEFAULTROUTE",
"peeropts : ENFORCE NEIGHBORAS yesno",
"peeropts : ENFORCE LOCALAS yesno",
"peeropts : ASOVERRIDE yesno",
"peeropts : MAXPREFIX NUMBER restart",
"peeropts : MAXPREFIX NUMBER OUT restart",
"peeropts : authconf",
"peeropts : TTLSECURITY yesno",
"peeropts : SET filter_set_opt",
"peeropts : SET '{' optnl filter_set_l optnl '}'",
"peeropts : mrtdump",
"peeropts : REFLECTOR",
"peeropts : REFLECTOR address",
"peeropts : DEPEND ON STRING",
"peeropts : DEMOTE STRING",
"peeropts : TRANSPARENT yesno",
"peeropts : LOG STRING",
"peeropts : REJECT ASSET yesno",
"peeropts : PORT port",
"peeropts : RDE EVALUATE STRING",
"restart :",
"restart : RESTART NUMBER",
"af : IPV4",
"af : IPV6",
"safi : NONE",
"safi : UNICAST",
"safi : VPN",
"safi : FLOWSPEC",
"nettype : STATIC",
"nettype : CONNECTED",
"authconf : TCP MD5SIG PASSWORD string",
"authconf : TCP MD5SIG KEY string",
"authconf : IPSEC espah IKE",
"authconf : IPSEC espah inout SPI NUMBER STRING STRING encspec",
"espah : ESP",
"espah : AH",
"encspec :",
"encspec : STRING STRING",
"filterrule : action quick filter_rib_h direction filter_peer_h filter_match_h filter_set",
"action : ALLOW",
"action : DENY",
"action : MATCH",
"quick :",
"quick : QUICK",
"direction : FROM",
"direction : TO",
"filter_rib_h :",
"filter_rib_h : RIB filter_rib",
"filter_rib_h : RIB '{' optnl filter_rib_l optnl '}'",
"filter_rib_l : filter_rib",
"filter_rib_l : filter_rib_l comma filter_rib",
"filter_rib : STRING",
"filter_peer_h : filter_peer",
"filter_peer_h : '{' optnl filter_peer_l optnl '}'",
"filter_peer_l : filter_peer",
"filter_peer_l : filter_peer_l comma filter_peer",
"filter_peer : ANY",
"filter_peer : address",
"filter_peer : AS as4number",
"filter_peer : GROUP STRING",
"filter_peer : EBGP",
"filter_peer : IBGP",
"filter_prefix_h : IPV4 prefixlenop",
"filter_prefix_h : IPV6 prefixlenop",
"filter_prefix_h : PREFIX filter_prefix",
"filter_prefix_h : PREFIX '{' filter_prefix_m '}'",
"filter_prefix_m : filter_prefix_l",
"filter_prefix_m : '{' filter_prefix_l '}'",
"filter_prefix_m : '{' filter_prefix_l '}' filter_prefix_m",
"filter_prefix_l : filter_prefix",
"filter_prefix_l : filter_prefix_l comma filter_prefix",
"filter_prefix : prefix prefixlenop",
"filter_as_h : filter_as_t",
"filter_as_h : '{' filter_as_t_l '}'",
"filter_as_t_l : filter_as_t",
"filter_as_t_l : filter_as_t_l comma filter_as_t",
"filter_as_t : filter_as_type filter_as",
"filter_as_t : filter_as_type '{' filter_as_l_h '}'",
"filter_as_t : filter_as_type ASSET STRING",
"filter_as_l_h : filter_as_l",
"filter_as_l_h : '{' filter_as_l '}'",
"filter_as_l_h : '{' filter_as_l '}' filter_as_l_h",
"filter_as_l : filter_as",
"filter_as_l : filter_as_l comma filter_as",
"filter_as : as4number_any",
"filter_as : NEIGHBORAS",
"filter_as : equalityop as4number_any",
"filter_as : as4number_any binaryop as4number_any",
"filter_match_h :",
"$$16 :",
"filter_match_h : $$16 filter_match",
"filter_match : filter_elm",
"filter_match : filter_match filter_elm",
"filter_elm : filter_prefix_h",
"filter_elm : filter_as_h",
"filter_elm : MAXASLEN NUMBER",
"filter_elm : MAXASSEQ NUMBER",
"filter_elm : community STRING",
"filter_elm : EXTCOMMUNITY STRING STRING",
"filter_elm : EXTCOMMUNITY OVS STRING",
"filter_elm : MAXCOMMUNITIES NUMBER",
"filter_elm : MAXEXTCOMMUNITIES NUMBER",
"filter_elm : MAXLARGECOMMUNITIES NUMBER",
"filter_elm : NEXTHOP address",
"filter_elm : NEXTHOP NEIGHBOR",
"filter_elm : PREFIXSET STRING prefixlenop",
"filter_elm : ORIGINSET STRING",
"filter_elm : OVS validity opt_priority",
"filter_elm : AVS aspa_validity",
"prefixlenop :",
"prefixlenop : LONGER",
"prefixlenop : MAXLEN NUMBER",
"prefixlenop : PREFIXLEN unaryop NUMBER",
"prefixlenop : PREFIXLEN NUMBER binaryop NUMBER",
"filter_as_type : AS",
"filter_as_type : SOURCEAS",
"filter_as_type : TRANSITAS",
"filter_as_type : PEERAS",
"filter_set :",
"filter_set : SET filter_set_opt",
"filter_set : SET '{' optnl filter_set_l optnl '}'",
"filter_set_l : filter_set_l comma filter_set_opt",
"filter_set_l : filter_set_opt",
"community : COMMUNITY",
"community : LARGECOMMUNITY",
"delete :",
"delete : DELETE",
"enforce :",
"enforce : ENFORCE",
"yesnoenforce : yesno",
"yesnoenforce : ENFORCE",
"filter_set_opt : LOCALPREF NUMBER",
"filter_set_opt : LOCALPREF '+' NUMBER",
"filter_set_opt : LOCALPREF '-' NUMBER",
"filter_set_opt : MED NUMBER",
"filter_set_opt : MED '+' NUMBER",
"filter_set_opt : MED '-' NUMBER",
"filter_set_opt : METRIC NUMBER",
"filter_set_opt : METRIC '+' NUMBER",
"filter_set_opt : METRIC '-' NUMBER",
"filter_set_opt : WEIGHT NUMBER",
"filter_set_opt : WEIGHT '+' NUMBER",
"filter_set_opt : WEIGHT '-' NUMBER",
"filter_set_opt : NEXTHOP address",
"filter_set_opt : NEXTHOP BLACKHOLE",
"filter_set_opt : NEXTHOP REJECT",
"filter_set_opt : NEXTHOP NOMODIFY",
"filter_set_opt : NEXTHOP SELF",
"filter_set_opt : PREPEND_SELF NUMBER",
"filter_set_opt : PREPEND_PEER NUMBER",
"filter_set_opt : ASOVERRIDE",
"filter_set_opt : PFTABLE STRING",
"filter_set_opt : RTLABEL STRING",
"filter_set_opt : community delete STRING",
"filter_set_opt : EXTCOMMUNITY delete STRING STRING",
"filter_set_opt : EXTCOMMUNITY delete OVS STRING",
"filter_set_opt : ORIGIN origincode",
"origincode : STRING",
"validity : STRING",
"opt_priority :",
"opt_priority : PRIORITY NUMBER",
"aspa_validity : STRING",
"optnl :",
"optnl : '\\n' optnl",
"comma :",
"comma : ','",
"comma : '\\n' optnl",
"comma : ',' '\\n' optnl",
"unaryop : '='",
"unaryop : NE",
"unaryop : LE",
"unaryop : '<'",
"unaryop : GE",
"unaryop : '>'",
"equalityop : '='",
"equalityop : NE",
"binaryop : '-'",
"binaryop : XRANGE",

};
#endif

#if YYDEBUG
int      yydebug;
#endif

int      yyerrflag;
int      yychar;
YYSTYPE  yyval;
YYSTYPE  yylval;
int      yynerrs;

#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
YYLTYPE  yyloc; /* position returned by actions */
YYLTYPE  yylloc; /* position from the lexer */
#endif

#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
#ifndef YYLLOC_DEFAULT
#define YYLLOC_DEFAULT(loc, rhs, n) \
do \
{ \
    if (n == 0) \
    { \
        (loc).first_line   = YYRHSLOC(rhs, 0).last_line; \
        (loc).first_column = YYRHSLOC(rhs, 0).last_column; \
        (loc).last_line    = YYRHSLOC(rhs, 0).last_line; \
        (loc).last_column  = YYRHSLOC(rhs, 0).last_column; \
    } \
    else \
    { \
        (loc).first_line   = YYRHSLOC(rhs, 1).first_line; \
        (loc).first_column = YYRHSLOC(rhs, 1).first_column; \
        (loc).last_line    = YYRHSLOC(rhs, n).last_line; \
        (loc).last_column  = YYRHSLOC(rhs, n).last_column; \
    } \
} while (0)
#endif /* YYLLOC_DEFAULT */
#endif /* defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED) */
#if YYBTYACC

#ifndef YYLVQUEUEGROWTH
#define YYLVQUEUEGROWTH 32
#endif
#endif /* YYBTYACC */

/* define the initial stack-sizes */
#ifdef YYSTACKSIZE
#undef YYMAXDEPTH
#define YYMAXDEPTH  YYSTACKSIZE
#else
#ifdef YYMAXDEPTH
#define YYSTACKSIZE YYMAXDEPTH
#else
#define YYSTACKSIZE 10000
#define YYMAXDEPTH  10000
#endif
#endif

#ifndef YYINITSTACKSIZE
#define YYINITSTACKSIZE 200
#endif

typedef struct {
    unsigned stacksize;
    YYINT    *s_base;
    YYINT    *s_mark;
    YYINT    *s_last;
    YYSTYPE  *l_base;
    YYSTYPE  *l_mark;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    YYLTYPE  *p_base;
    YYLTYPE  *p_mark;
#endif
} YYSTACKDATA;
#if YYBTYACC

struct YYParseState_s
{
    struct YYParseState_s *save;    /* Previously saved parser state */
    YYSTACKDATA            yystack; /* saved parser stack */
    int                    state;   /* saved parser state */
    int                    errflag; /* saved error recovery status */
    int                    lexeme;  /* saved index of the conflict lexeme in the lexical queue */
    YYINT                  ctry;    /* saved index in yyctable[] for this conflict */
};
typedef struct YYParseState_s YYParseState;
#endif /* YYBTYACC */
/* variables for the parser stack */
static YYSTACKDATA yystack;
#if YYBTYACC

/* Current parser state */
static YYParseState *yyps = NULL;

/* yypath != NULL: do the full parse, starting at *yypath parser state. */
static YYParseState *yypath = NULL;

/* Base of the lexical value queue */
static YYSTYPE *yylvals = NULL;

/* Current position at lexical value queue */
static YYSTYPE *yylvp = NULL;

/* End position of lexical value queue */
static YYSTYPE *yylve = NULL;

/* The last allocated position at the lexical value queue */
static YYSTYPE *yylvlim = NULL;

#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
/* Base of the lexical position queue */
static YYLTYPE *yylpsns = NULL;

/* Current position at lexical position queue */
static YYLTYPE *yylpp = NULL;

/* End position of lexical position queue */
static YYLTYPE *yylpe = NULL;

/* The last allocated position at the lexical position queue */
static YYLTYPE *yylplim = NULL;
#endif

/* Current position at lexical token queue */
static YYINT  *yylexp = NULL;

static YYINT  *yylexemes = NULL;
#endif /* YYBTYACC */
#line 3553 "parse.y"

struct keywords {
	const char	*k_name;
	int		 k_val;
};

int
yyerror(const char *fmt, ...)
{
	va_list		 ap;
	char		*msg;

	file->errors++;
	va_start(ap, fmt);
	if (vasprintf(&msg, fmt, ap) == -1)
		fatalx("yyerror vasprintf");
	va_end(ap);
	logit(LOG_CRIT, "%s:%d: %s", file->name, yylval.lineno, msg);
	free(msg);
	return (0);
}

int
kw_cmp(const void *k, const void *e)
{
	return (strcmp(k, ((const struct keywords *)e)->k_name));
}

int
lookup(char *s)
{
	/* this has to be sorted always */
	static const struct keywords keywords[] = {
		{ "AS",			AS },
		{ "EVPN",		EVPN },
		{ "IPv4",		IPV4 },
		{ "IPv6",		IPV6 },
		{ "add-path",		ADDPATH },
		{ "ah",			AH },
		{ "allow",		ALLOW },
		{ "announce",		ANNOUNCE },
		{ "any",		ANY },
		{ "as-4byte",		AS4BYTE },
		{ "as-override",	ASOVERRIDE },
		{ "as-set",		ASSET },
		{ "aspa-set",		ASPASET },
		{ "avs",		AVS },
		{ "blackhole",		BLACKHOLE },
		{ "community",		COMMUNITY },
		{ "compare",		COMPARE },
		{ "connect-retry",	CONNECTRETRY },
		{ "connected",		CONNECTED },
		{ "customer-as",	CUSTOMERAS },
		{ "default-route",	DEFAULTROUTE },
		{ "delete",		DELETE },
		{ "demote",		DEMOTE },
		{ "deny",		DENY },
		{ "depend",		DEPEND },
		{ "descr",		DESCR },
		{ "down",		DOWN },
		{ "dump",		DUMP },
		{ "ebgp",		EBGP },
		{ "enforce",		ENFORCE },
		{ "enhanced",		ENHANCED },
		{ "esp",		ESP },
		{ "evaluate",		EVALUATE },
		{ "expires",		EXPIRES },
		{ "export",		EXPORT },
		{ "export-target",	EXPORTTRGT },
		{ "ext-community",	EXTCOMMUNITY },
		{ "extended",		EXTENDED },
		{ "fib-priority",	FIBPRIORITY },
		{ "fib-update",		FIBUPDATE },
		{ "filtered",		FILTERED },
		{ "flags",		FLAGS },
		{ "flowspec",		FLOWSPEC },
		{ "fragment",		FRAGMENT },
		{ "from",		FROM },
		{ "graceful",		GRACEFUL },
		{ "group",		GROUP },
		{ "holdtime",		HOLDTIME },
		{ "ibgp",		IBGP },
		{ "ignore",		IGNORE },
		{ "ike",		IKE },
		{ "import-target",	IMPORTTRGT },
		{ "in",			IN },
		{ "include",		INCLUDE },
		{ "inet",		IPV4 },
		{ "inet6",		IPV6 },
		{ "ipsec",		IPSEC },
		{ "key",		KEY },
		{ "large-community",	LARGECOMMUNITY },
		{ "listen",		LISTEN },
		{ "local-address",	LOCALADDR },
		{ "local-as",		LOCALAS },
		{ "localpref",		LOCALPREF },
		{ "log",		LOG },
		{ "match",		MATCH },
		{ "max",		MAX },
		{ "max-as-len",		MAXASLEN },
		{ "max-as-seq",		MAXASSEQ },
		{ "max-communities",	MAXCOMMUNITIES },
		{ "max-ext-communities",	MAXEXTCOMMUNITIES },
		{ "max-large-communities",	MAXLARGECOMMUNITIES },
		{ "max-prefix",		MAXPREFIX },
		{ "maxlen",		MAXLEN },
		{ "md5sig",		MD5SIG },
		{ "med",		MED },
		{ "message",		MESSAGE },
		{ "metric",		METRIC },
		{ "min",		YMIN },
		{ "min-version",	MINVERSION },
		{ "multihop",		MULTIHOP },
		{ "neighbor",		NEIGHBOR },
		{ "neighbor-as",	NEIGHBORAS },
		{ "network",		NETWORK },
		{ "nexthop",		NEXTHOP },
		{ "no-modify",		NOMODIFY },
		{ "none",		NONE },
		{ "notification",	NOTIFICATION },
		{ "on",			ON },
		{ "or-longer",		LONGER },
		{ "origin",		ORIGIN },
		{ "origin-set",		ORIGINSET },
		{ "out",		OUT },
		{ "ovs",		OVS },
		{ "passive",		PASSIVE },
		{ "password",		PASSWORD },
		{ "peer-as",		PEERAS },
		{ "pftable",		PFTABLE },
		{ "plus",		PLUS },
		{ "policy",		POLICY },
		{ "port",		PORT },
		{ "prefix",		PREFIX },
		{ "prefix-set",		PREFIXSET },
		{ "prefixlen",		PREFIXLEN },
		{ "prepend-neighbor",	PREPEND_PEER },
		{ "prepend-self",	PREPEND_SELF },
		{ "priority",		PRIORITY },
		{ "proto",		PROTO },
		{ "provider-as",	PROVIDERAS },
		{ "qualify",		QUALIFY },
		{ "quick",		QUICK },
		{ "rd",			RD },
		{ "rde",		RDE },
		{ "recv",		RECV },
		{ "refresh",		REFRESH },
		{ "reject",		REJECT },
		{ "remote-as",		REMOTEAS },
		{ "restart",		RESTART },
		{ "restricted",		RESTRICTED },
		{ "rib",		RIB },
		{ "roa-set",		ROASET },
		{ "role",		ROLE },
		{ "route-reflector",	REFLECTOR },
		{ "router-id",		ROUTERID },
		{ "rtable",		RTABLE },
		{ "rtlabel",		RTLABEL },
		{ "rtr",		RTR },
		{ "self",		SELF },
		{ "send",		SEND },
		{ "set",		SET },
		{ "socket",		SOCKET },
		{ "source-as",		SOURCEAS },
		{ "spi",		SPI },
		{ "staletime",		STALETIME },
		{ "static",		STATIC },
		{ "tcp",		TCP },
		{ "to",			TO },
		{ "tos",		TOS },
		{ "transit-as",		TRANSITAS },
		{ "transparent-as",	TRANSPARENT },
		{ "ttl-security",	TTLSECURITY },
		{ "unicast",		UNICAST },
		{ "via",		VIA },
		{ "vpn",		VPN },
		{ "weight",		WEIGHT },
	};
	const struct keywords	*p;

	p = bsearch(s, keywords, nitems(keywords), sizeof(keywords[0]), kw_cmp);

	if (p)
		return (p->k_val);
	else
		return (STRING);
}

#define START_EXPAND	1
#define DONE_EXPAND	2

static int	expanding;

int
igetc(void)
{
	int	c;

	while (1) {
		if (file->ungetpos > 0)
			c = file->ungetbuf[--file->ungetpos];
		else
			c = getc(file->stream);

		if (c == START_EXPAND)
			expanding = 1;
		else if (c == DONE_EXPAND)
			expanding = 0;
		else
			break;
	}
	return (c);
}

int
lgetc(int quotec)
{
	int		c, next;

	if (quotec) {
		if ((c = igetc()) == EOF) {
			yyerror("reached end of file while parsing "
			    "quoted string");
			if (file == topfile || popfile() == EOF)
				return (EOF);
			return (quotec);
		}
		return (c);
	}

	while ((c = igetc()) == '\\') {
		next = igetc();
		if (next != '\n') {
			c = next;
			break;
		}
		yylval.lineno = file->lineno;
		file->lineno++;
	}

	if (c == EOF) {
		/*
		 * Fake EOL when hit EOF for the first time. This gets line
		 * count right if last line in included file is syntactically
		 * invalid and has no newline.
		 */
		if (file->eof_reached == 0) {
			file->eof_reached = 1;
			return ('\n');
		}
		while (c == EOF) {
			if (file == topfile || popfile() == EOF)
				return (EOF);
			c = igetc();
		}
	}
	return (c);
}

void
lungetc(int c)
{
	if (c == EOF)
		return;

	if (file->ungetpos >= file->ungetsize) {
		void *p = reallocarray(file->ungetbuf, file->ungetsize, 2);
		if (p == NULL)
			err(1, "lungetc");
		file->ungetbuf = p;
		file->ungetsize *= 2;
	}
	file->ungetbuf[file->ungetpos++] = c;
}

int
findeol(void)
{
	int	c;

	/* skip to either EOF or the first real EOL */
	while (1) {
		c = lgetc(0);
		if (c == '\n') {
			file->lineno++;
			break;
		}
		if (c == EOF)
			break;
	}
	return (ERROR);
}

int
expand_macro(void)
{
	char	 buf[MACRO_NAME_LEN];
	char	*p, *val;
	int	 c;

	p = buf;
	while (1) {
		if ((c = lgetc('$')) == EOF)
			return (ERROR);
		if (p + 1 >= buf + sizeof(buf) - 1) {
			yyerror("macro name too long");
			return (ERROR);
		}
		if (isalnum(c) || c == '_') {
			*p++ = c;
			continue;
		}
		*p = '\0';
		lungetc(c);
		break;
	}
	val = symget(buf);
	if (val == NULL) {
		yyerror("macro '%s' not defined", buf);
		return (ERROR);
	}
	p = val + strlen(val) - 1;
	lungetc(DONE_EXPAND);
	while (p >= val) {
		lungetc((unsigned char)*p);
		p--;
	}
	lungetc(START_EXPAND);
	return (0);
}

int
yylex(void)
{
	char	 buf[8096];
	char	*p;
	int	 quotec, next, c;
	int	 token;

top:
	p = buf;
	while ((c = lgetc(0)) == ' ' || c == '\t')
		; /* nothing */

	yylval.lineno = file->lineno;
	if (c == '#')
		while ((c = lgetc(0)) != '\n' && c != EOF)
			; /* nothing */
	if (c == '$' && !expanding) {
		c = expand_macro();
		if (c != 0)
			return (c);
		goto top;
	}

	switch (c) {
	case '\'':
	case '"':
		quotec = c;
		while (1) {
			if ((c = lgetc(quotec)) == EOF)
				return (0);
			if (c == '\n') {
				file->lineno++;
				continue;
			} else if (c == '\\') {
				if ((next = lgetc(quotec)) == EOF)
					return (0);
				if (next == quotec || next == ' ' ||
				    next == '\t')
					c = next;
				else if (next == '\n') {
					file->lineno++;
					continue;
				} else
					lungetc(next);
			} else if (c == quotec) {
				*p = '\0';
				break;
			} else if (c == '\0') {
				yyerror("syntax error: unterminated quote");
				return (findeol());
			}
			if (p + 1 >= buf + sizeof(buf) - 1) {
				yyerror("string too long");
				return (findeol());
			}
			*p++ = c;
		}
		yylval.v.string = strdup(buf);
		if (yylval.v.string == NULL)
			fatal("yylex: strdup");
		return (STRING);
	case '!':
		next = lgetc(0);
		if (next == '=')
			return (NE);
		lungetc(next);
		break;
	case '<':
		next = lgetc(0);
		if (next == '=')
			return (LE);
		lungetc(next);
		break;
	case '>':
		next = lgetc(0);
		if (next == '<')
			return (XRANGE);
		else if (next == '=')
			return (GE);
		lungetc(next);
		break;
	}

#define allowed_to_end_number(x) \
	(isspace(x) || x == ')' || x == ',' || x == '/' || x == '}' || x == '=')

	if (c == '-' || isdigit(c)) {
		do {
			*p++ = c;
			if ((size_t)(p-buf) >= sizeof(buf)) {
				yyerror("string too long");
				return (findeol());
			}
		} while ((c = lgetc(0)) != EOF && isdigit(c));
		lungetc(c);
		if (p == buf + 1 && buf[0] == '-')
			goto nodigits;
		if (c == EOF || allowed_to_end_number(c)) {
			const char *errstr = NULL;

			*p = '\0';
			yylval.v.number = strtonum(buf, LLONG_MIN,
			    LLONG_MAX, &errstr);
			if (errstr) {
				yyerror("\"%s\" invalid number: %s",
				    buf, errstr);
				return (findeol());
			}
			return (NUMBER);
		} else {
nodigits:
			while (p > buf + 1)
				lungetc((unsigned char)*--p);
			c = (unsigned char)*--p;
			if (c == '-')
				return (c);
		}
	}

#define allowed_in_string(x) \
	(isalnum(x) || (ispunct(x) && x != '(' && x != ')' && \
	x != '{' && x != '}' && x != '<' && x != '>' && \
	x != '!' && x != '=' && x != '/' && x != '#' && \
	x != ','))

	if (isalnum(c) || c == ':' || c == '_' || c == '*') {
		do {
			if (c == '$' && !expanding) {
				c = expand_macro();
				if (c != 0)
					return (c);
			} else
				*p++ = c;

			if ((size_t)(p-buf) >= sizeof(buf)) {
				yyerror("string too long");
				return (findeol());
			}
		} while ((c = lgetc(0)) != EOF && (allowed_in_string(c)));
		lungetc(c);
		*p = '\0';
		if ((token = lookup(buf)) == STRING)
			if ((yylval.v.string = strdup(buf)) == NULL)
				fatal("yylex: strdup");
		return (token);
	}
	if (c == '\n') {
		yylval.lineno = file->lineno;
		file->lineno++;
	}
	if (c == EOF)
		return (0);
	return (c);
}

int
check_file_secrecy(int fd, const char *fname)
{
	struct stat	st;

	if (fstat(fd, &st)) {
		log_warn("cannot stat %s", fname);
		return (-1);
	}
	return (0);
}

struct file *
pushfile(const char *name, int secret)
{
	struct file	*nfile;

	if ((nfile = calloc(1, sizeof(struct file))) == NULL) {
		log_warn("%s", __func__);
		return (NULL);
	}
	if ((nfile->name = strdup(name)) == NULL) {
		log_warn("%s", __func__);
		free(nfile);
		return (NULL);
	}
	if ((nfile->stream = fopen(nfile->name, "r")) == NULL) {
		log_warn("%s: %s", __func__, nfile->name);
		free(nfile->name);
		free(nfile);
		return (NULL);
	}
	if (secret &&
	    check_file_secrecy(fileno(nfile->stream), nfile->name)) {
		fclose(nfile->stream);
		free(nfile->name);
		free(nfile);
		return (NULL);
	}
	nfile->lineno = TAILQ_EMPTY(&files) ? 1 : 0;
	nfile->ungetsize = 16;
	nfile->ungetbuf = malloc(nfile->ungetsize);
	if (nfile->ungetbuf == NULL) {
		log_warn("%s", __func__);
		fclose(nfile->stream);
		free(nfile->name);
		free(nfile);
		return (NULL);
	}
	TAILQ_INSERT_TAIL(&files, nfile, entry);
	return (nfile);
}

int
popfile(void)
{
	struct file	*prev;

	if ((prev = TAILQ_PREV(file, files, entry)) != NULL)
		prev->errors += file->errors;

	TAILQ_REMOVE(&files, file, entry);
	fclose(file->stream);
	free(file->name);
	free(file->ungetbuf);
	free(file);
	file = prev;
	return (file ? 0 : EOF);
}

static void
init_config(struct bgpd_config *c)
{
	u_int rdomid;

	c->min_holdtime = MIN_HOLDTIME;
	c->holdtime = INTERVAL_HOLD;
	c->staletime = INTERVAL_STALE;
	c->connectretry = INTERVAL_CONNECTRETRY;
	c->bgpid = get_bgpid();
	c->fib_priority = kr_default_prio();
	c->default_tableid = getrtable();
	if (!ktable_exists(c->default_tableid, &rdomid))
		fatalx("current routing table %u does not exist",
		    c->default_tableid);
	if (rdomid != c->default_tableid)
		fatalx("current routing table %u is not a routing domain",
		    c->default_tableid);

	if (asprintf(&c->csock, "%s.%d", SOCKET_NAME, c->default_tableid) == -1)
		fatal(NULL);
}

struct bgpd_config *
parse_config(const char *filename, struct peer_head *ph,
    struct rtr_config_head *rh)
{
	struct sym		*sym, *next;
	struct rde_rib		*rr;
	struct network		*n;
	int			 errors = 0;

	conf = new_config();
	init_config(conf);

	if ((filter_l = calloc(1, sizeof(struct filter_head))) == NULL)
		fatal(NULL);
	if ((peerfilter_l = calloc(1, sizeof(struct filter_head))) == NULL)
		fatal(NULL);
	if ((groupfilter_l = calloc(1, sizeof(struct filter_head))) == NULL)
		fatal(NULL);
	TAILQ_INIT(filter_l);
	TAILQ_INIT(peerfilter_l);
	TAILQ_INIT(groupfilter_l);

	curpeer = NULL;
	curgroup = NULL;

	cur_peers = ph;
	cur_rtrs = rh;
	new_peers = &conf->peers;
	netconf = &conf->networks;

	if ((rr = add_rib("Adj-RIB-In")) == NULL)
		fatal("add_rib failed");
	rr->flags = F_RIB_NOFIB | F_RIB_NOEVALUATE;
	if ((rr = add_rib("Loc-RIB")) == NULL)
		fatal("add_rib failed");
	rib_add_fib(rr, conf->default_tableid);
	rr->flags = F_RIB_LOCAL;

	if ((file = pushfile(filename, 1)) == NULL)
		goto errors;
	topfile = file;

	yyparse();
	errors = file->errors;
	popfile();

	/* check that we dont try to announce our own routes */
	TAILQ_FOREACH(n, netconf, entry)
		if (n->net.priority == conf->fib_priority) {
			errors++;
			logit(LOG_CRIT, "network priority %d == fib-priority "
			    "%d is not allowed.",
			    n->net.priority, conf->fib_priority);
		}

	/* Free macros and check which have not been used. */
	TAILQ_FOREACH_SAFE(sym, &symhead, entry, next) {
		if ((cmd_opts & BGPD_OPT_VERBOSE2) && !sym->used)
			fprintf(stderr, "warning: macro \"%s\" not "
			    "used\n", sym->nam);
		if (!sym->persist) {
			free(sym->nam);
			free(sym->val);
			TAILQ_REMOVE(&symhead, sym, entry);
			free(sym);
		}
	}

	if (!conf->as) {
		log_warnx("configuration error: AS not given");
		errors++;
	}

	/* clear the globals */
	curpeer = NULL;
	curgroup = NULL;
	cur_peers = NULL;
	new_peers = NULL;
	netconf = NULL;
	curflow = NULL;

	if (errors) {
errors:
		while ((rr = SIMPLEQ_FIRST(&ribnames)) != NULL) {
			SIMPLEQ_REMOVE_HEAD(&ribnames, entry);
			free(rr);
		}

		filterlist_free(filter_l);
		filterlist_free(peerfilter_l);
		filterlist_free(groupfilter_l);

		free_config(conf);
		return (NULL);
	}

	/* Create default listeners if none where specified. */
	if (TAILQ_EMPTY(conf->listen_addrs)) {
		struct listen_addr *la;

		if ((la = calloc(1, sizeof(struct listen_addr))) == NULL)
			fatal("setup_listeners calloc");
		la->fd = -1;
		la->flags = DEFAULT_LISTENER;
		la->reconf = RECONF_REINIT;
		la->sa_len = sizeof(struct sockaddr_in);
		((struct sockaddr_in *)&la->sa)->sin_family = AF_INET;
		((struct sockaddr_in *)&la->sa)->sin_addr.s_addr =
		    htonl(INADDR_ANY);
		((struct sockaddr_in *)&la->sa)->sin_port = htons(BGP_PORT);
		TAILQ_INSERT_TAIL(conf->listen_addrs, la, entry);

		if ((la = calloc(1, sizeof(struct listen_addr))) == NULL)
			fatal("setup_listeners calloc");
		la->fd = -1;
		la->flags = DEFAULT_LISTENER;
		la->reconf = RECONF_REINIT;
		la->sa_len = sizeof(struct sockaddr_in6);
		((struct sockaddr_in6 *)&la->sa)->sin6_family = AF_INET6;
		((struct sockaddr_in6 *)&la->sa)->sin6_port = htons(BGP_PORT);
		TAILQ_INSERT_TAIL(conf->listen_addrs, la, entry);
	}

	/* update clusterid in case it was not set explicitly */
	if ((conf->flags & BGPD_FLAG_REFLECTOR) && conf->clusterid == 0)
		conf->clusterid = conf->bgpid;

	/*
	 * Concatenate filter list and static group and peer filtersets
	 * together. Static group sets come first then peer sets
	 * last normal filter rules.
	 */
	TAILQ_CONCAT(conf->filters, groupfilter_l, entry);
	TAILQ_CONCAT(conf->filters, peerfilter_l, entry);
	TAILQ_CONCAT(conf->filters, filter_l, entry);

	optimize_filters(conf->filters);

	free(filter_l);
	free(peerfilter_l);
	free(groupfilter_l);

	return (conf);
}

int
symset(const char *nam, const char *val, int persist)
{
	struct sym	*sym;

	TAILQ_FOREACH(sym, &symhead, entry) {
		if (strcmp(nam, sym->nam) == 0)
			break;
	}

	if (sym != NULL) {
		if (sym->persist == 1)
			return (0);
		else {
			free(sym->nam);
			free(sym->val);
			TAILQ_REMOVE(&symhead, sym, entry);
			free(sym);
		}
	}
	if ((sym = calloc(1, sizeof(*sym))) == NULL)
		return (-1);

	sym->nam = strdup(nam);
	if (sym->nam == NULL) {
		free(sym);
		return (-1);
	}
	sym->val = strdup(val);
	if (sym->val == NULL) {
		free(sym->nam);
		free(sym);
		return (-1);
	}
	sym->used = 0;
	sym->persist = persist;
	TAILQ_INSERT_TAIL(&symhead, sym, entry);
	return (0);
}

int
cmdline_symset(char *s)
{
	char	*sym, *val;
	int	ret;

	if ((val = strrchr(s, '=')) == NULL)
		return (-1);
	sym = strndup(s, val - s);
	if (sym == NULL)
		fatal("%s: strndup", __func__);
	ret = symset(sym, val + 1, 1);
	free(sym);

	return (ret);
}

char *
symget(const char *nam)
{
	struct sym	*sym;

	TAILQ_FOREACH(sym, &symhead, entry) {
		if (strcmp(nam, sym->nam) == 0) {
			sym->used = 1;
			return (sym->val);
		}
	}
	return (NULL);
}

static int
cmpcommunity(struct community *a, struct community *b)
{
	if (a->flags > b->flags)
		return 1;
	if (a->flags < b->flags)
		return -1;
	if (a->data1 > b->data1)
		return 1;
	if (a->data1 < b->data1)
		return -1;
	if (a->data2 > b->data2)
		return 1;
	if (a->data2 < b->data2)
		return -1;
	if (a->data3 > b->data3)
		return 1;
	if (a->data3 < b->data3)
		return -1;
	return 0;
}

static int
getcommunity(char *s, int large, uint32_t *val, uint32_t *flag)
{
	long long	 max = USHRT_MAX;
	const char	*errstr;

	*flag = 0;
	*val = 0;
	if (strcmp(s, "*") == 0) {
		*flag = COMMUNITY_ANY;
		return 0;
	} else if (strcmp(s, "neighbor-as") == 0) {
		*flag = COMMUNITY_NEIGHBOR_AS;
		return 0;
	} else if (strcmp(s, "local-as") == 0) {
		*flag = COMMUNITY_LOCAL_AS;
		return 0;
	}
	if (large)
		max = UINT_MAX;
	*val = strtonum(s, 0, max, &errstr);
	if (errstr) {
		yyerror("Community %s is %s (max: %lld)", s, errstr, max);
		return -1;
	}
	return 0;
}

static void
setcommunity(struct community *c, uint32_t as, uint32_t data,
    uint32_t asflag, uint32_t dataflag)
{
	c->flags = COMMUNITY_TYPE_BASIC;
	c->flags |= asflag << 8;
	c->flags |= dataflag << 16;
	c->data1 = as;
	c->data2 = data;
	c->data3 = 0;
}

static int
parselargecommunity(struct community *c, char *s)
{
	char *p, *q;
	uint32_t dflag1, dflag2, dflag3;

	if ((p = strchr(s, ':')) == NULL) {
		yyerror("Bad community syntax");
		return (-1);
	}
	*p++ = 0;

	if ((q = strchr(p, ':')) == NULL) {
		yyerror("Bad community syntax");
		return (-1);
	}
	*q++ = 0;

	if (getcommunity(s, 1, &c->data1, &dflag1) == -1 ||
	    getcommunity(p, 1, &c->data2, &dflag2) == -1 ||
	    getcommunity(q, 1, &c->data3, &dflag3) == -1)
		return (-1);
	c->flags = COMMUNITY_TYPE_LARGE;
	c->flags |= dflag1 << 8;
	c->flags |= dflag2 << 16;
	c->flags |= dflag3 << 24;
	return (0);
}

int
parsecommunity(struct community *c, int type, char *s)
{
	char *p;
	uint32_t as, data, asflag, dataflag;

	if (type == COMMUNITY_TYPE_LARGE)
		return parselargecommunity(c, s);

	/* Well-known communities */
	if (strcasecmp(s, "GRACEFUL_SHUTDOWN") == 0) {
		setcommunity(c, COMMUNITY_WELLKNOWN,
		    COMMUNITY_GRACEFUL_SHUTDOWN, 0, 0);
		return (0);
	} else if (strcasecmp(s, "NO_EXPORT") == 0) {
		setcommunity(c, COMMUNITY_WELLKNOWN,
		    COMMUNITY_NO_EXPORT, 0, 0);
		return (0);
	} else if (strcasecmp(s, "NO_ADVERTISE") == 0) {
		setcommunity(c, COMMUNITY_WELLKNOWN,
		    COMMUNITY_NO_ADVERTISE, 0, 0);
		return (0);
	} else if (strcasecmp(s, "NO_EXPORT_SUBCONFED") == 0) {
		setcommunity(c, COMMUNITY_WELLKNOWN,
		    COMMUNITY_NO_EXPSUBCONFED, 0, 0);
		return (0);
	} else if (strcasecmp(s, "NO_PEER") == 0) {
		setcommunity(c, COMMUNITY_WELLKNOWN,
		    COMMUNITY_NO_PEER, 0, 0);
		return (0);
	} else if (strcasecmp(s, "BLACKHOLE") == 0) {
		setcommunity(c, COMMUNITY_WELLKNOWN,
		    COMMUNITY_BLACKHOLE, 0, 0);
		return (0);
	}

	if ((p = strchr(s, ':')) == NULL) {
		yyerror("Bad community syntax");
		return (-1);
	}
	*p++ = 0;

	if (getcommunity(s, 0, &as, &asflag) == -1 ||
	    getcommunity(p, 0, &data, &dataflag) == -1)
		return (-1);
	setcommunity(c, as, data, asflag, dataflag);
	return (0);
}

static int
parsesubtype(char *name, int *type, int *subtype)
{
	const struct ext_comm_pairs *cp;
	int found = 0;

	for (cp = iana_ext_comms; cp->subname != NULL; cp++) {
		if (strcmp(name, cp->subname) == 0) {
			if (found == 0) {
				*type = cp->type;
				*subtype = cp->subtype;
			}
			found++;
		}
	}
	if (found > 1)
		*type = -1;
	return (found);
}

static int
parseextvalue(int type, char *s, uint32_t *v, uint32_t *flag)
{
	const char	*errstr;
	char		*p;
	struct in_addr	 ip;
	uint32_t	 uvalh, uval;

	if (type != -1) {
		/* nothing */
	} else if (strcmp(s, "neighbor-as") == 0) {
		*flag = COMMUNITY_NEIGHBOR_AS;
		*v = 0;
		return EXT_COMMUNITY_TRANS_TWO_AS;
	} else if (strcmp(s, "local-as") == 0) {
		*flag = COMMUNITY_LOCAL_AS;
		*v = 0;
		return EXT_COMMUNITY_TRANS_TWO_AS;
	} else if ((p = strchr(s, '.')) == NULL) {
		/* AS_PLAIN number (4 or 2 byte) */
		strtonum(s, 0, USHRT_MAX, &errstr);
		if (errstr == NULL)
			type = EXT_COMMUNITY_TRANS_TWO_AS;
		else
			type = EXT_COMMUNITY_TRANS_FOUR_AS;
	} else if (strchr(p + 1, '.') == NULL) {
		/* AS_DOT number (4-byte) */
		type = EXT_COMMUNITY_TRANS_FOUR_AS;
	} else {
		/* more than one dot -> IP address */
		type = EXT_COMMUNITY_TRANS_IPV4;
	}

	switch (type & EXT_COMMUNITY_VALUE) {
	case EXT_COMMUNITY_TRANS_TWO_AS:
		uval = strtonum(s, 0, USHRT_MAX, &errstr);
		if (errstr) {
			yyerror("Bad ext-community %s is %s", s, errstr);
			return (-1);
		}
		*v = uval;
		break;
	case EXT_COMMUNITY_TRANS_FOUR_AS:
		if ((p = strchr(s, '.')) == NULL) {
			uval = strtonum(s, 0, UINT_MAX, &errstr);
			if (errstr) {
				yyerror("Bad ext-community %s is %s", s,
				    errstr);
				return (-1);
			}
			*v = uval;
			break;
		}
		*p++ = '\0';
		uvalh = strtonum(s, 0, USHRT_MAX, &errstr);
		if (errstr) {
			yyerror("Bad ext-community %s is %s", s, errstr);
			return (-1);
		}
		uval = strtonum(p, 0, USHRT_MAX, &errstr);
		if (errstr) {
			yyerror("Bad ext-community %s is %s", p, errstr);
			return (-1);
		}
		*v = uval | (uvalh << 16);
		break;
	case EXT_COMMUNITY_TRANS_IPV4:
		if (inet_pton(AF_INET, s, &ip) != 1) {
			yyerror("Bad ext-community %s not parseable", s);
			return (-1);
		}
		*v = ntohl(ip.s_addr);
		break;
	default:
		fatalx("%s: unexpected type %d", __func__, type);
	}
	return (type);
}

int
parseextcommunity(struct community *c, char *t, char *s)
{
	const struct ext_comm_pairs *cp;
	char		*p, *ep;
	uint64_t	 ullval;
	uint32_t	 uval, uval2, dflag1 = 0, dflag2 = 0;
	int		 type = 0, subtype = 0;

	if (strcmp(t, "*") == 0 && strcmp(s, "*") == 0) {
		c->flags = COMMUNITY_TYPE_EXT;
		c->flags |= COMMUNITY_ANY << 24;
		return (0);
	}
	if (parsesubtype(t, &type, &subtype) == 0) {
		yyerror("Bad ext-community unknown type");
		return (-1);
	}

	switch (type) {
	case EXT_COMMUNITY_TRANS_TWO_AS:
	case EXT_COMMUNITY_TRANS_FOUR_AS:
	case EXT_COMMUNITY_TRANS_IPV4:
	case EXT_COMMUNITY_GEN_TWO_AS:
	case EXT_COMMUNITY_GEN_FOUR_AS:
	case EXT_COMMUNITY_GEN_IPV4:
	case -1:
		if (strcmp(s, "*") == 0) {
			dflag1 = COMMUNITY_ANY;
			break;
		}
		if ((p = strchr(s, ':')) == NULL) {
			yyerror("Bad ext-community %s", s);
			return (-1);
		}
		*p++ = '\0';
		if ((type = parseextvalue(type, s, &uval, &dflag1)) == -1)
			return (-1);

		switch (type) {
		case EXT_COMMUNITY_TRANS_TWO_AS:
		case EXT_COMMUNITY_GEN_TWO_AS:
			if (getcommunity(p, 1, &uval2, &dflag2) == -1)
				return (-1);
			break;
		case EXT_COMMUNITY_TRANS_IPV4:
		case EXT_COMMUNITY_TRANS_FOUR_AS:
		case EXT_COMMUNITY_GEN_IPV4:
		case EXT_COMMUNITY_GEN_FOUR_AS:
			if (getcommunity(p, 0, &uval2, &dflag2) == -1)
				return (-1);
			break;
		default:
			fatalx("parseextcommunity: unexpected result");
		}

		c->data1 = uval;
		c->data2 = uval2;
		break;
	case EXT_COMMUNITY_TRANS_OPAQUE:
	case EXT_COMMUNITY_TRANS_EVPN:
		if (strcmp(s, "*") == 0) {
			dflag1 = COMMUNITY_ANY;
			break;
		}
		errno = 0;
		ullval = strtoull(s, &ep, 0);
		if (s[0] == '\0' || *ep != '\0') {
			yyerror("Bad ext-community bad value");
			return (-1);
		}
		if (errno == ERANGE && ullval > EXT_COMMUNITY_OPAQUE_MAX) {
			yyerror("Bad ext-community value too big");
			return (-1);
		}
		c->data1 = ullval >> 32;
		c->data2 = ullval;
		break;
	case EXT_COMMUNITY_NON_TRANS_OPAQUE:
		if (subtype == EXT_COMMUNITY_SUBTYPE_OVS) {
			if (strcmp(s, "valid") == 0) {
				c->data2 = EXT_COMMUNITY_OVS_VALID;
				break;
			} else if (strcmp(s, "invalid") == 0) {
				c->data2 = EXT_COMMUNITY_OVS_INVALID;
				break;
			} else if (strcmp(s, "not-found") == 0) {
				c->data2 = EXT_COMMUNITY_OVS_NOTFOUND;
				break;
			} else if (strcmp(s, "*") == 0) {
				dflag1 = COMMUNITY_ANY;
				break;
			}
		}
		yyerror("Bad ext-community %s", s);
		return (-1);
	}

	c->data3 = type << 8 | subtype;

	/* special handling of ext-community rt * since type is not known */
	if (dflag1 == COMMUNITY_ANY && type == -1) {
		c->flags = COMMUNITY_TYPE_EXT;
		c->flags |= dflag1 << 8;
		return (0);
	}

	/* verify type/subtype combo */
	for (cp = iana_ext_comms; cp->subname != NULL; cp++) {
		if (cp->type == type && cp->subtype == subtype) {
			c->flags = COMMUNITY_TYPE_EXT;
			c->flags |= dflag1 << 8;
			c->flags |= dflag2 << 16;
			return (0);
		}
	}

	yyerror("Bad ext-community bad format for type");
	return (-1);
}

struct peer *
alloc_peer(void)
{
	struct peer	*p;

	if ((p = calloc(1, sizeof(struct peer))) == NULL)
		fatal("new_peer");

	/* some sane defaults */
	p->state = STATE_NONE;
	p->reconf_action = RECONF_REINIT;
	p->conf.distance = 1;
	p->conf.export_type = EXPORT_UNSET;
	p->conf.capabilities.refresh = 1;
	p->conf.capabilities.grestart.restart = 1;
	p->conf.capabilities.as4byte = 1;
	p->conf.capabilities.policy = 1;
	p->conf.local_as = conf->as;
	p->conf.local_short_as = conf->short_as;
	p->conf.remote_port = BGP_PORT;

	if (conf->flags & BGPD_FLAG_DECISION_TRANS_AS)
		p->conf.flags |= PEERFLAG_TRANS_AS;
	if (conf->flags & BGPD_FLAG_DECISION_ALL_PATHS)
		p->conf.flags |= PEERFLAG_EVALUATE_ALL;
	if (conf->flags & BGPD_FLAG_PERMIT_AS_SET)
		p->conf.flags |= PEERFLAG_PERMIT_AS_SET;

	return (p);
}

struct peer *
new_peer(void)
{
	struct peer		*p;

	p = alloc_peer();

	if (curgroup != NULL) {
		p->conf = curgroup->conf;
		p->auth_conf = curgroup->auth_conf;
		p->conf.groupid = curgroup->conf.id;
	}
	return (p);
}

struct peer *
new_group(void)
{
	return (alloc_peer());
}

int
add_mrtconfig(enum mrt_type type, char *name, int timeout, struct peer *p,
    char *rib)
{
	struct mrt	*m, *n;

	LIST_FOREACH(m, conf->mrt, entry) {
		if ((rib && strcmp(rib, m->rib)) ||
		    (!rib && *m->rib))
			continue;
		if (p == NULL) {
			if (m->peer_id != 0 || m->group_id != 0)
				continue;
		} else {
			if (m->peer_id != p->conf.id ||
			    m->group_id != p->conf.groupid)
				continue;
		}
		if (m->type == type) {
			yyerror("only one mrtdump per type allowed.");
			return (-1);
		}
	}

	if ((n = calloc(1, sizeof(struct mrt_config))) == NULL)
		fatal("add_mrtconfig");

	n->type = type;
	n->state = MRT_STATE_OPEN;
	if (strlcpy(MRT2MC(n)->name, name, sizeof(MRT2MC(n)->name)) >=
	    sizeof(MRT2MC(n)->name)) {
		yyerror("filename \"%s\" too long: max %zu",
		    name, sizeof(MRT2MC(n)->name) - 1);
		free(n);
		return (-1);
	}
	TAILQ_INIT(&MRT2MC(n)->timer);
	MRT2MC(n)->ReopenTimerInterval = timeout;
	if (p != NULL) {
		if (curgroup == p) {
			n->peer_id = 0;
			n->group_id = p->conf.id;
		} else {
			n->peer_id = p->conf.id;
			n->group_id = 0;
		}
	}
	if (rib) {
		if (!find_rib(rib)) {
			yyerror("rib \"%s\" does not exist.", rib);
			free(n);
			return (-1);
		}
		if (strlcpy(n->rib, rib, sizeof(n->rib)) >=
		    sizeof(n->rib)) {
			yyerror("rib name \"%s\" too long: max %zu",
			    name, sizeof(n->rib) - 1);
			free(n);
			return (-1);
		}
	}

	LIST_INSERT_HEAD(conf->mrt, n, entry);

	return (0);
}

struct rde_rib *
add_rib(char *name)
{
	struct rde_rib	*rr;

	if ((rr = find_rib(name)) == NULL) {
		if ((rr = calloc(1, sizeof(*rr))) == NULL) {
			log_warn("add_rib");
			return (NULL);
		}
		if (strlcpy(rr->name, name, sizeof(rr->name)) >=
		    sizeof(rr->name)) {
			yyerror("rib name \"%s\" too long: max %zu",
			    name, sizeof(rr->name) - 1);
			free(rr);
			return (NULL);
		}
		rr->flags = F_RIB_NOFIB;
		SIMPLEQ_INSERT_TAIL(&ribnames, rr, entry);
	}
	return (rr);
}

struct rde_rib *
find_rib(char *name)
{
	struct rde_rib	*rr;

	SIMPLEQ_FOREACH(rr, &ribnames, entry) {
		if (!strcmp(rr->name, name))
			return (rr);
	}
	return (NULL);
}

int
rib_add_fib(struct rde_rib *rr, u_int rtableid)
{
	u_int	rdom;

	if (!ktable_exists(rtableid, &rdom)) {
		yyerror("rtable id %u does not exist", rtableid);
		return (-1);
	}
	/*
	 * conf->default_tableid is also a rdomain because that is checked
	 * in init_config()
	 */
	if (rdom != conf->default_tableid) {
		log_warnx("rtable %u does not belong to rdomain %u",
		    rtableid, conf->default_tableid);
		return (-1);
	}
	rr->rtableid = rtableid;
	rr->flags &= ~F_RIB_NOFIB;
	return (0);
}

struct prefixset *
find_prefixset(char *name, struct prefixset_head *p)
{
	struct prefixset *ps;

	SIMPLEQ_FOREACH(ps, p, entry) {
		if (!strcmp(ps->name, name))
			return (ps);
	}
	return (NULL);
}

int
get_id(struct peer *newpeer)
{
	static uint32_t id = PEER_ID_STATIC_MIN;
	struct peer	*p = NULL;

	/* check if the peer already existed before */
	if (newpeer->conf.remote_addr.aid) {
		/* neighbor */
		if (cur_peers)
			RB_FOREACH(p, peer_head, cur_peers)
				if (p->conf.remote_masklen ==
				    newpeer->conf.remote_masklen &&
				    memcmp(&p->conf.remote_addr,
				    &newpeer->conf.remote_addr,
				    sizeof(p->conf.remote_addr)) == 0)
					break;
		if (p) {
			newpeer->conf.id = p->conf.id;
			return (0);
		}
	} else {
		/* group */
		if (cur_peers)
			RB_FOREACH(p, peer_head, cur_peers)
				if (strcmp(p->conf.group,
				    newpeer->conf.group) == 0)
					break;
		if (p) {
			newpeer->conf.id = p->conf.groupid;
			return (0);
		}
	}

	/* else new one */
	if (id < PEER_ID_STATIC_MAX) {
		newpeer->conf.id = id++;
		return (0);
	}

	return (-1);
}

int
merge_prefixspec(struct filter_prefix *p, struct filter_prefixlen *pl)
{
	uint8_t max_len = 0;

	switch (p->addr.aid) {
	case AID_INET:
	case AID_VPN_IPv4:
		max_len = 32;
		break;
	case AID_INET6:
	case AID_VPN_IPv6:
		max_len = 128;
		break;
	}

	if (pl->op == OP_NONE) {
		p->len_min = p->len_max = p->len;
		return (0);
	}

	if (pl->len_min == -1)
		pl->len_min = p->len;
	if (pl->len_max == -1)
		pl->len_max = max_len;

	if (pl->len_max > max_len) {
		yyerror("prefixlen %d too big, limit %d",
		    pl->len_max, max_len);
		return (-1);
	}
	if (pl->len_min > pl->len_max) {
		yyerror("prefixlen %d too big, limit %d",
		    pl->len_min, pl->len_max);
		return (-1);
	}
	if (pl->len_min < p->len) {
		yyerror("prefixlen %d smaller than prefix, limit %d",
		    pl->len_min, p->len);
		return (-1);
	}

	p->op = pl->op;
	p->len_min = pl->len_min;
	p->len_max = pl->len_max;
	return (0);
}

int
expand_rule(struct filter_rule *rule, struct filter_rib_l *rib,
    struct filter_peers_l *peer, struct filter_match_l *match,
    struct filter_set_head *set)
{
	struct filter_rule	*r;
	struct filter_rib_l	*rb, *rbnext;
	struct filter_peers_l	*p, *pnext;
	struct filter_prefix_l	*prefix, *prefix_next;
	struct filter_as_l	*a, *anext;
	struct filter_set	*s;

	rb = rib;
	do {
		p = peer;
		do {
			a = match->as_l;
			do {
				prefix = match->prefix_l;
				do {
					if ((r = calloc(1,
					    sizeof(struct filter_rule))) ==
						 NULL) {
						log_warn("expand_rule");
						return (-1);
					}

					memcpy(r, rule, sizeof(*r));
					memcpy(&r->match, match,
					    sizeof(struct filter_match));
					filterset_copy(set, &r->set);

					if (rb != NULL)
						strlcpy(r->rib, rb->name,
						    sizeof(r->rib));

					if (p != NULL)
						memcpy(&r->peer, &p->p,
						    sizeof(r->peer));

					if (prefix != NULL)
						memcpy(&r->match.prefix,
						    &prefix->p,
						    sizeof(r->match.prefix));

					if (a != NULL)
						memcpy(&r->match.as, &a->a,
						    sizeof(struct filter_as));

					TAILQ_INSERT_TAIL(filter_l, r, entry);

					if (prefix != NULL)
						prefix = prefix->next;
				} while (prefix != NULL);

				if (a != NULL)
					a = a->next;
			} while (a != NULL);

			if (p != NULL)
				p = p->next;
		} while (p != NULL);

		if (rb != NULL)
			rb = rb->next;
	} while (rb != NULL);

	for (rb = rib; rb != NULL; rb = rbnext) {
		rbnext = rb->next;
		free(rb);
	}

	for (p = peer; p != NULL; p = pnext) {
		pnext = p->next;
		free(p);
	}

	for (a = match->as_l; a != NULL; a = anext) {
		anext = a->next;
		free(a);
	}

	for (prefix = match->prefix_l; prefix != NULL; prefix = prefix_next) {
		prefix_next = prefix->next;
		free(prefix);
	}

	if (set != NULL) {
		while ((s = TAILQ_FIRST(set)) != NULL) {
			TAILQ_REMOVE(set, s, entry);
			free(s);
		}
		free(set);
	}

	return (0);
}

static int
h2i(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	else if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	else if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	else
		return -1;
}

int
str2key(char *s, char *dest, size_t max_len)
{
	size_t	i;

	if (strlen(s) / 2 > max_len) {
		yyerror("key too long");
		return (-1);
	}

	if (strlen(s) % 2) {
		yyerror("key must be of even length");
		return (-1);
	}

	for (i = 0; i < strlen(s) / 2; i++) {
		int hi, lo;

		hi = h2i(s[2 * i]);
		lo = h2i(s[2 * i + 1]);
		if (hi == -1 || lo == -1) {
			yyerror("key must be specified in hex");
			return (-1);
		}
		dest[i] = (hi << 4) | lo;
	}

	return (0);
}

int
neighbor_consistent(struct peer *p)
{
	struct bgpd_addr *local_addr;
	struct peer *xp;

	switch (p->conf.remote_addr.aid) {
	case AID_INET:
		local_addr = &p->conf.local_addr_v4;
		break;
	case AID_INET6:
		local_addr = &p->conf.local_addr_v6;
		break;
	default:
		yyerror("Bad address family for remote-addr");
		return (-1);
	}

	/* with any form of ipsec local-address is required */
	if ((p->auth_conf.method == AUTH_IPSEC_IKE_ESP ||
	    p->auth_conf.method == AUTH_IPSEC_IKE_AH ||
	    p->auth_conf.method == AUTH_IPSEC_MANUAL_ESP ||
	    p->auth_conf.method == AUTH_IPSEC_MANUAL_AH) &&
	    local_addr->aid == AID_UNSPEC) {
		yyerror("neighbors with any form of IPsec configured "
		    "need local-address to be specified");
		return (-1);
	}

	/* with static keying we need both directions */
	if ((p->auth_conf.method == AUTH_IPSEC_MANUAL_ESP ||
	    p->auth_conf.method == AUTH_IPSEC_MANUAL_AH) &&
	    (!p->auth_conf.spi_in || !p->auth_conf.spi_out)) {
		yyerror("with manual keyed IPsec, SPIs and keys "
		    "for both directions are required");
		return (-1);
	}

	if (!conf->as) {
		yyerror("AS needs to be given before neighbor definitions");
		return (-1);
	}

	/* set default values if they where undefined */
	p->conf.ebgp = (p->conf.remote_as != conf->as);
	if (p->conf.enforce_as == ENFORCE_AS_UNDEF)
		p->conf.enforce_as = p->conf.ebgp ?
		    ENFORCE_AS_ON : ENFORCE_AS_OFF;
	if (p->conf.enforce_local_as == ENFORCE_AS_UNDEF)
		p->conf.enforce_local_as = ENFORCE_AS_ON;

	if (p->conf.remote_as == 0 && !p->conf.template) {
		yyerror("peer AS may not be zero");
		return (-1);
	}

	/* EBGP neighbors are not allowed in route reflector clusters */
	if (p->conf.reflector_client && p->conf.ebgp) {
		yyerror("EBGP neighbors are not allowed in route "
		    "reflector clusters");
		return (-1);
	}

	/* BGP role and RFC 9234 role are only valid for EBGP neighbors */
	if (!p->conf.ebgp) {
		p->conf.role = ROLE_NONE;
		p->conf.capabilities.policy = 0;
	} else if (p->conf.role == ROLE_NONE) {
		/* no role, no policy capability */
		p->conf.capabilities.policy = 0;
	}

	/* check for duplicate peer definitions */
	RB_FOREACH(xp, peer_head, new_peers)
		if (xp->conf.remote_masklen ==
		    p->conf.remote_masklen &&
		    memcmp(&xp->conf.remote_addr,
		    &p->conf.remote_addr,
		    sizeof(p->conf.remote_addr)) == 0)
			break;
	if (xp != NULL) {
		char *descr = log_fmt_peer(&p->conf);
		yyerror("duplicate %s", descr);
		free(descr);
		return (-1);
	}

	return (0);
}

static void
filterset_add(struct filter_set_head *sh, struct filter_set *s)
{
	struct filter_set	*t;

	TAILQ_FOREACH(t, sh, entry) {
		if (s->type < t->type) {
			TAILQ_INSERT_BEFORE(t, s, entry);
			return;
		}
		if (s->type == t->type) {
			switch (s->type) {
			case ACTION_SET_COMMUNITY:
			case ACTION_DEL_COMMUNITY:
				switch (cmpcommunity(&s->action.community,
				    &t->action.community)) {
				case -1:
					TAILQ_INSERT_BEFORE(t, s, entry);
					return;
				case 0:
					break;
				case 1:
					continue;
				}
				break;
			case ACTION_SET_NEXTHOP:
				/* only last nexthop per AF matters */
				if (s->action.nexthop.aid <
				    t->action.nexthop.aid) {
					TAILQ_INSERT_BEFORE(t, s, entry);
					return;
				} else if (s->action.nexthop.aid ==
				    t->action.nexthop.aid) {
					t->action.nexthop = s->action.nexthop;
					break;
				}
				continue;
			case ACTION_SET_NEXTHOP_BLACKHOLE:
			case ACTION_SET_NEXTHOP_REJECT:
			case ACTION_SET_NEXTHOP_NOMODIFY:
			case ACTION_SET_NEXTHOP_SELF:
				/* set it only once */
				break;
			case ACTION_SET_LOCALPREF:
			case ACTION_SET_MED:
			case ACTION_SET_WEIGHT:
				/* only last set matters */
				t->action.metric = s->action.metric;
				break;
			case ACTION_SET_RELATIVE_LOCALPREF:
			case ACTION_SET_RELATIVE_MED:
			case ACTION_SET_RELATIVE_WEIGHT:
				/* sum all relative numbers */
				t->action.relative += s->action.relative;
				break;
			case ACTION_SET_ORIGIN:
				/* only last set matters */
				t->action.origin = s->action.origin;
				break;
			case ACTION_PFTABLE:
				/* only last set matters */
				strlcpy(t->action.pftable, s->action.pftable,
				    sizeof(t->action.pftable));
				break;
			case ACTION_RTLABEL:
				/* only last set matters */
				strlcpy(t->action.rtlabel, s->action.rtlabel,
				    sizeof(t->action.rtlabel));
				break;
			default:
				break;
			}
			free(s);
			return;
		}
	}

	TAILQ_INSERT_TAIL(sh, s, entry);
}

int
merge_filterset(struct filter_set_head *sh, struct filter_set *s)
{
	struct filter_set	*t;

	TAILQ_FOREACH(t, sh, entry) {
		/*
		 * need to cycle across the full list because even
		 * if types are not equal filterset_cmp() may return 0.
		 */
		if (filterset_cmp(s, t) == 0) {
			if (s->type == ACTION_SET_COMMUNITY)
				yyerror("community is already set");
			else if (s->type == ACTION_DEL_COMMUNITY)
				yyerror("community will already be deleted");
			else
				yyerror("redefining set parameter %s",
				    filterset_name(s->type));
			return (-1);
		}
	}

	filterset_add(sh, s);
	return (0);
}

static int
filter_equal(struct filter_rule *fa, struct filter_rule *fb)
{
	if (fa == NULL || fb == NULL)
		return 0;
	if (fa->action != fb->action || fa->quick != fb->quick ||
	    fa->dir != fb->dir)
		return 0;
	if (memcmp(&fa->peer, &fb->peer, sizeof(fa->peer)))
		return 0;
	if (memcmp(&fa->match, &fb->match, sizeof(fa->match)))
		return 0;

	return 1;
}

/* do a basic optimization by folding equal rules together */
void
optimize_filters(struct filter_head *fh)
{
	struct filter_rule *r, *nr;

	TAILQ_FOREACH_SAFE(r, fh, entry, nr) {
		while (filter_equal(r, nr)) {
			struct filter_set	*t;

			while ((t = TAILQ_FIRST(&nr->set)) != NULL) {
				TAILQ_REMOVE(&nr->set, t, entry);
				filterset_add(&r->set, t);
			}

			TAILQ_REMOVE(fh, nr, entry);
			free(nr);
			nr = TAILQ_NEXT(r, entry);
		}
	}
}

struct filter_rule *
get_rule(enum action_types type)
{
	struct filter_rule	*r;
	int			 out;

	switch (type) {
	case ACTION_SET_PREPEND_SELF:
	case ACTION_SET_NEXTHOP_NOMODIFY:
	case ACTION_SET_NEXTHOP_SELF:
		out = 1;
		break;
	default:
		out = 0;
		break;
	}
	r = (curpeer == curgroup) ? curgroup_filter[out] : curpeer_filter[out];
	if (r == NULL) {
		if ((r = calloc(1, sizeof(struct filter_rule))) == NULL)
			fatal(NULL);
		r->quick = 0;
		r->dir = out ? DIR_OUT : DIR_IN;
		r->action = ACTION_NONE;
		TAILQ_INIT(&r->set);
		if (curpeer == curgroup) {
			/* group */
			r->peer.groupid = curgroup->conf.id;
			curgroup_filter[out] = r;
		} else {
			/* peer */
			r->peer.peerid = curpeer->conf.id;
			curpeer_filter[out] = r;
		}
	}
	return (r);
}

struct set_table *curset;
static int
new_as_set(char *name)
{
	struct as_set *aset;

	if (as_sets_lookup(&conf->as_sets, name) != NULL) {
		yyerror("as-set \"%s\" already exists", name);
		return -1;
	}

	aset = as_sets_new(&conf->as_sets, name, 0, sizeof(uint32_t));
	if (aset == NULL)
		fatal(NULL);

	curset = aset->set;
	return 0;
}

static void
add_as_set(uint32_t as)
{
	if (curset == NULL)
		fatalx("%s: bad mojo jojo", __func__);

	if (set_add(curset, &as, 1) != 0)
		fatal(NULL);
}

static void
done_as_set(void)
{
	curset = NULL;
}

static struct prefixset *
new_prefix_set(char *name, int is_roa)
{
	const char *type = "prefix-set";
	struct prefixset_head *sets = &conf->prefixsets;
	struct prefixset *pset;

	if (is_roa) {
		type = "origin-set";
		sets = &conf->originsets;
	}

	if (find_prefixset(name, sets) != NULL) {
		yyerror("%s \"%s\" already exists", type, name);
		return NULL;
	}
	if ((pset = calloc(1, sizeof(*pset))) == NULL)
		fatal("prefixset");
	if (strlcpy(pset->name, name, sizeof(pset->name)) >=
	    sizeof(pset->name)) {
		yyerror("%s \"%s\" too long: max %zu", type,
		    name, sizeof(pset->name) - 1);
		free(pset);
		return NULL;
	}
	RB_INIT(&pset->psitems);
	RB_INIT(&pset->roaitems);
	return pset;
}

static void
add_roa_set(struct prefixset_item *npsi, uint32_t as, uint8_t max,
    time_t expires)
{
	struct roa *roa, *r;

	if ((roa = calloc(1, sizeof(*roa))) == NULL)
		fatal("add_roa_set");

	roa->aid = npsi->p.addr.aid;
	roa->prefixlen = npsi->p.len;
	roa->maxlen = max;
	roa->priority = ROA_PRIORITY_DEFAULT;
	roa->asnum = as;
	roa->expires = expires;
	switch (roa->aid) {
	case AID_INET:
		roa->prefix.inet = npsi->p.addr.v4;
		break;
	case AID_INET6:
		roa->prefix.inet6 = npsi->p.addr.v6;
		break;
	default:
		fatalx("Bad address family for roa_set address");
	}

	r = RB_INSERT(roa_tree, curroatree, roa);
	if (r != NULL) {
		/* just ignore duplicates */
		if (r->priority < roa->priority)
			r->priority = roa->priority;
		if (r->expires != 0 && expires != 0 && expires > r->expires)
			r->expires = expires;
		free(roa);
	}
}

static struct rtr_config *
get_rtr(struct bgpd_addr *addr)
{
	struct rtr_config *n;

	n = calloc(1, sizeof(*n));
	if (n == NULL) {
		yyerror("out of memory");
		return NULL;
	}

	n->remote_addr = *addr;
	n->priority = ROA_PRIORITY_DEFAULT;
	strlcpy(n->descr, log_addr(addr), sizeof(currtr->descr));

	return n;
}

static int
insert_rtr(struct rtr_config *new)
{
	static uint32_t id;
	struct rtr_config *r;

	if (id == UINT32_MAX) {
		yyerror("out of rtr session IDs");
		return -1;
	}

	SIMPLEQ_FOREACH(r, &conf->rtrs, entry)
		if (memcmp(&r->remote_addr, &new->remote_addr,
		    sizeof(r->remote_addr)) == 0 &&
		    r->remote_port == new->remote_port) {
			yyerror("duplicate rtr session to %s:%u",
			    log_addr(&new->remote_addr), new->remote_port);
			return -1;
		}

	if (cur_rtrs)
		SIMPLEQ_FOREACH(r, cur_rtrs, entry)
			if (memcmp(&r->remote_addr, &new->remote_addr,
			    sizeof(r->remote_addr)) == 0 &&
			    r->remote_port == new->remote_port) {
				new->id = r->id;
				break;
			}

	if (new->id == 0)
		new->id = ++id;

	SIMPLEQ_INSERT_TAIL(&conf->rtrs, new, entry);

	return 0;
}

static int
merge_aspa_set(uint32_t as, struct aspa_tas_l *tas, time_t expires)
{
	struct aspa_set	*aspa, needle = { .as = as };
	uint32_t i, num, *newtas;

	aspa = RB_FIND(aspa_tree, &conf->aspa, &needle);
	if (aspa == NULL) {
		if ((aspa = calloc(1, sizeof(*aspa))) == NULL) {
			yyerror("out of memory");
			return -1;
		}
		aspa->as = as;
		aspa->expires = expires;
		RB_INSERT(aspa_tree, &conf->aspa, aspa);
	}

	if (MAX_ASPA_SPAS_COUNT - aspa->num <= tas->num) {
		yyerror("too many providers for customer-as %u", as);
		return -1;
	}
	num = aspa->num + tas->num;
	newtas = recallocarray(aspa->tas, aspa->num, num, sizeof(uint32_t));
	if (newtas == NULL) {
		yyerror("out of memory");
		return -1;
	}
	/* fill starting at the end since the tas list is reversed */
	if (num > 0) {
		for (i = num - 1; tas; tas = tas->next, i--)
			newtas[i] = tas->as;
	}

	aspa->num = num;
	aspa->tas = newtas;

	/* take the longest expiry time, same logic as for ROA entries */
	if (aspa->expires != 0 && expires != 0 && expires > aspa->expires)
		aspa->expires = expires;

	return 0;
}

static int
kw_casecmp(const void *k, const void *e)
{
	return (strcasecmp(k, ((const struct keywords *)e)->k_name));
}

static int
map_tos(char *s, int *val)
{
	/* DiffServ Codepoints and other TOS mappings */
	const struct keywords	 toswords[] = {
		{ "af11",		IPTOS_DSCP_AF11 },
		{ "af12",		IPTOS_DSCP_AF12 },
		{ "af13",		IPTOS_DSCP_AF13 },
		{ "af21",		IPTOS_DSCP_AF21 },
		{ "af22",		IPTOS_DSCP_AF22 },
		{ "af23",		IPTOS_DSCP_AF23 },
		{ "af31",		IPTOS_DSCP_AF31 },
		{ "af32",		IPTOS_DSCP_AF32 },
		{ "af33",		IPTOS_DSCP_AF33 },
		{ "af41",		IPTOS_DSCP_AF41 },
		{ "af42",		IPTOS_DSCP_AF42 },
		{ "af43",		IPTOS_DSCP_AF43 },
		{ "critical",		IPTOS_PREC_CRITIC_ECP },
		{ "cs0",		IPTOS_DSCP_CS0 },
		{ "cs1",		IPTOS_DSCP_CS1 },
		{ "cs2",		IPTOS_DSCP_CS2 },
		{ "cs3",		IPTOS_DSCP_CS3 },
		{ "cs4",		IPTOS_DSCP_CS4 },
		{ "cs5",		IPTOS_DSCP_CS5 },
		{ "cs6",		IPTOS_DSCP_CS6 },
		{ "cs7",		IPTOS_DSCP_CS7 },
		{ "ef",			IPTOS_DSCP_EF },
		{ "inetcontrol",	IPTOS_PREC_INTERNETCONTROL },
		{ "lowdelay",		IPTOS_LOWDELAY },
		{ "netcontrol",		IPTOS_PREC_NETCONTROL },
		{ "reliability",	IPTOS_RELIABILITY },
		{ "throughput",		IPTOS_THROUGHPUT },
		{ "va",			IPTOS_DSCP_VA },
	};
	const struct keywords	*p;

	p = bsearch(s, toswords, nitems(toswords), sizeof(toswords[0]),
	    kw_casecmp);

	if (p) {
		*val = p->k_val;
		return (1);
	}
	return (0);
}

static int
getservice(char *n)
{
	struct servent	*s;

	s = getservbyname(n, "tcp");
	if (s == NULL)
		s = getservbyname(n, "udp");
	if (s == NULL)
		return -1;
	return s->s_port;
}

static int
parse_flags(char *s)
{
	const char *flags = FLOWSPEC_TCP_FLAG_STRING;
	char *p, *q;
	uint8_t f = 0;

	if (curflow->type == FLOWSPEC_TYPE_FRAG) {
		if (curflow->aid == AID_INET)
			flags = FLOWSPEC_FRAG_STRING4;
		else
			flags = FLOWSPEC_FRAG_STRING6;
	}

	for (p = s; *p; p++) {
		if ((q = strchr(flags, *p)) == NULL)
			return -1;
		f |= 1 << (q - flags);
	}
	return (f ? f : 0xff);
}

static void
component_finish(int type, uint8_t *data, int len)
{
	uint8_t *last;
	int i;

	switch (type) {
	case FLOWSPEC_TYPE_DEST:
	case FLOWSPEC_TYPE_SOURCE:
		/* nothing to do */
		return;
	default:
		break;
	}

	i = 0;
	do {
		last = data + i;
		i += FLOWSPEC_OP_LEN(*last) + 1;
	} while (i < len);
	*last |= FLOWSPEC_OP_EOL;
}

static struct flowspec_config *
flow_to_flowspec(struct flowspec_context *ctx)
{
	struct flowspec_config *f;
	int i, len = 0;
	uint8_t aid;

	switch (ctx->aid) {
	case AID_INET:
		aid = AID_FLOWSPECv4;
		break;
	case AID_INET6:
		aid = AID_FLOWSPECv6;
		break;
	default:
		return NULL;
	}

	for (i = FLOWSPEC_TYPE_MIN; i < FLOWSPEC_TYPE_MAX; i++)
		if (ctx->components[i] != NULL)
			len += ctx->complen[i] + 1;

	f = flowspec_alloc(aid, len);
	if (f == NULL)
		return NULL;

	len = 0;
	for (i = FLOWSPEC_TYPE_MIN; i < FLOWSPEC_TYPE_MAX; i++)
		if (ctx->components[i] != NULL) {
			f->flow->data[len++] = i;
			component_finish(i, ctx->components[i],
			    ctx->complen[i]);
			memcpy(f->flow->data + len, ctx->components[i],
			    ctx->complen[i]);
			len += ctx->complen[i];
		}

	return f;
}

static void
flow_free(struct flowspec_context *ctx)
{
	int i;

	for (i = 0; i < FLOWSPEC_TYPE_MAX; i++)
		free(ctx->components[i]);
	free(ctx);
}

static int
push_prefix(struct bgpd_addr *addr, uint8_t len)
{
	void *data;
	uint8_t *comp;
	int complen, l;

	if (curflow->components[curflow->addr_type] != NULL) {
		yyerror("flowspec address already set");
		return -1;
	}

	if (curflow->aid != addr->aid) {
		yyerror("wrong address family for flowspec address");
		return -1;
	}

	switch (curflow->aid) {
	case AID_INET:
		complen = PREFIX_SIZE(len);
		data = &addr->v4;
		break;
	case AID_INET6:
		/* IPv6 includes an offset byte */
		complen = PREFIX_SIZE(len) + 1;
		data = &addr->v6;
		break;
	default:
		yyerror("unsupported address family for flowspec address");
		return -1;
	}
	comp = malloc(complen);
	if (comp == NULL) {
		yyerror("out of memory");
		return -1;
	}

	l = 0;
	comp[l++] = len;
	if (curflow->aid == AID_INET6)
		comp[l++] = 0;
	memcpy(comp + l, data, complen - l);

	curflow->complen[curflow->addr_type] = complen;
	curflow->components[curflow->addr_type] = comp;

	return 0;
}

static int
push_binop(uint8_t binop, long long val)
{
	uint8_t *comp;
	int complen;
	uint8_t u8;

	if (val < 0 || val > 0xff) {
		yyerror("unsupported value for flowspec bin_op");
		return -1;
	}
	u8 = val;

	complen = curflow->complen[curflow->type];
	comp = realloc(curflow->components[curflow->type],
	    complen + 2);
	if (comp == NULL) {
		yyerror("out of memory");
		return -1;
	}

	comp[complen++] = binop;
	comp[complen++] = u8;
	curflow->complen[curflow->type] = complen;
	curflow->components[curflow->type] = comp;

	return 0;
}

static uint8_t
component_numop(enum comp_ops op, int and, int len)
{
	uint8_t flag = 0;

	switch (op) {
	case OP_EQ:
		flag |= FLOWSPEC_OP_NUM_EQ;
		break;
	case OP_NE:
		flag |= FLOWSPEC_OP_NUM_NOT;
		break;
	case OP_LE:
		flag |= FLOWSPEC_OP_NUM_LE;
		break;
	case OP_LT:
		flag |= FLOWSPEC_OP_NUM_LT;
		break;
	case OP_GE:
		flag |= FLOWSPEC_OP_NUM_GE;
		break;
	case OP_GT:
		flag |= FLOWSPEC_OP_NUM_GT;
		break;
	default:
		fatalx("unsupported op");
	}

	switch (len) {
	case 2:
		flag |= 1 << FLOWSPEC_OP_LEN_SHIFT;
		break;
	case 4:
		flag |= 2 << FLOWSPEC_OP_LEN_SHIFT;
		break;
	case 8:
		flag |= 3 << FLOWSPEC_OP_LEN_SHIFT;
		break;
	}

	if (and)
		flag |= FLOWSPEC_OP_AND;

	return flag;
}

static int
push_numop(enum comp_ops op, int and, long long val)
{
	uint8_t *comp;
	void *data;
	uint32_t u32;
	uint16_t u16;
	uint8_t u8;
	int len, complen;

	if (val < 0 || val > 0xffffffff) {
		yyerror("unsupported value for flowspec num_op");
		return -1;
	} else if (val <= 255) {
		len = 1;
		u8 = val;
		data = &u8;
	} else if (val <= 0xffff) {
		len = 2;
		u16 = htons(val);
		data = &u16;
	} else {
		len = 4;
		u32 = htonl(val);
		data = &u32;
	}

	complen = curflow->complen[curflow->type];
	comp = realloc(curflow->components[curflow->type],
	    complen + len + 1);
	if (comp == NULL) {
		yyerror("out of memory");
		return -1;
	}

	comp[complen++] = component_numop(op, and, len);
	memcpy(comp + complen, data, len);
	complen += len;
	curflow->complen[curflow->type] = complen;
	curflow->components[curflow->type] = comp;

	return 0;
}

static int
push_unary_numop(enum comp_ops op, long long val)
{
	return push_numop(op, 0, val);
}

static int
push_binary_numop(enum comp_ops op, long long min, long long max)
{
	switch (op) {
	case OP_RANGE:
		if (push_numop(OP_GE, 0, min) == -1)
			return -1;
		return push_numop(OP_LE, 1, max);
	case OP_XRANGE:
		if (push_numop(OP_LT, 0, min) == -1)
			return -1;
		return push_numop(OP_GT, 0, max);
	default:
		yyerror("unsupported binary flowspec num_op");
		return -1;
	}
}

struct icmptypeent {
	const char *name;
	u_int8_t type;
};

struct icmpcodeent {
	const char *name;
	u_int8_t type;
	u_int8_t code;
};

static const struct icmptypeent icmp_type[] = {
	{ "echoreq",	ICMP_ECHO },
	{ "echorep",	ICMP_ECHOREPLY },
	{ "unreach",	ICMP_UNREACH },
	{ "squench",	ICMP_SOURCEQUENCH },
	{ "redir",	ICMP_REDIRECT },
	{ "althost",	ICMP_ALTHOSTADDR },
	{ "routeradv",	ICMP_ROUTERADVERT },
	{ "routersol",	ICMP_ROUTERSOLICIT },
	{ "timex",	ICMP_TIMXCEED },
	{ "paramprob",	ICMP_PARAMPROB },
	{ "timereq",	ICMP_TSTAMP },
	{ "timerep",	ICMP_TSTAMPREPLY },
	{ "inforeq",	ICMP_IREQ },
	{ "inforep",	ICMP_IREQREPLY },
	{ "maskreq",	ICMP_MASKREQ },
	{ "maskrep",	ICMP_MASKREPLY },
	{ "trace",	ICMP_TRACEROUTE },
	{ "dataconv",	ICMP_DATACONVERR },
	{ "mobredir",	ICMP_MOBILE_REDIRECT },
	{ "ipv6-where",	ICMP_IPV6_WHEREAREYOU },
	{ "ipv6-here",	ICMP_IPV6_IAMHERE },
	{ "mobregreq",	ICMP_MOBILE_REGREQUEST },
	{ "mobregrep",	ICMP_MOBILE_REGREPLY },
	{ "skip",	ICMP_SKIP },
	{ "photuris",	ICMP_PHOTURIS },
};

static const struct icmptypeent icmp6_type[] = {
	{ "unreach",	ICMP6_DST_UNREACH },
	{ "toobig",	ICMP6_PACKET_TOO_BIG },
	{ "timex",	ICMP6_TIME_EXCEEDED },
	{ "paramprob",	ICMP6_PARAM_PROB },
	{ "echoreq",	ICMP6_ECHO_REQUEST },
	{ "echorep",	ICMP6_ECHO_REPLY },
	{ "groupqry",	ICMP6_MEMBERSHIP_QUERY },
	{ "listqry",	MLD_LISTENER_QUERY },
	{ "grouprep",	ICMP6_MEMBERSHIP_REPORT },
	{ "listenrep",	MLD_LISTENER_REPORT },
	{ "groupterm",	ICMP6_MEMBERSHIP_REDUCTION },
	{ "listendone", MLD_LISTENER_DONE },
	{ "routersol",	ND_ROUTER_SOLICIT },
	{ "routeradv",	ND_ROUTER_ADVERT },
	{ "neighbrsol", ND_NEIGHBOR_SOLICIT },
	{ "neighbradv", ND_NEIGHBOR_ADVERT },
	{ "redir",	ND_REDIRECT },
	{ "routrrenum", ICMP6_ROUTER_RENUMBERING },
	{ "wrureq",	ICMP6_WRUREQUEST },
	{ "wrurep",	ICMP6_WRUREPLY },
	{ "fqdnreq",	ICMP6_FQDN_QUERY },
	{ "fqdnrep",	ICMP6_FQDN_REPLY },
	{ "niqry",	ICMP6_NI_QUERY },
	{ "nirep",	ICMP6_NI_REPLY },
	{ "mtraceresp",	MLD_MTRACE_RESP },
	{ "mtrace",	MLD_MTRACE },
	{ "listenrepv2", MLDV2_LISTENER_REPORT },
};

static const struct icmpcodeent icmp_code[] = {
	{ "net-unr",		ICMP_UNREACH,	ICMP_UNREACH_NET },
	{ "host-unr",		ICMP_UNREACH,	ICMP_UNREACH_HOST },
	{ "proto-unr",		ICMP_UNREACH,	ICMP_UNREACH_PROTOCOL },
	{ "port-unr",		ICMP_UNREACH,	ICMP_UNREACH_PORT },
	{ "needfrag",		ICMP_UNREACH,	ICMP_UNREACH_NEEDFRAG },
	{ "srcfail",		ICMP_UNREACH,	ICMP_UNREACH_SRCFAIL },
	{ "net-unk",		ICMP_UNREACH,	ICMP_UNREACH_NET_UNKNOWN },
	{ "host-unk",		ICMP_UNREACH,	ICMP_UNREACH_HOST_UNKNOWN },
	{ "isolate",		ICMP_UNREACH,	ICMP_UNREACH_ISOLATED },
	{ "net-prohib",		ICMP_UNREACH,	ICMP_UNREACH_NET_PROHIB },
	{ "host-prohib",	ICMP_UNREACH,	ICMP_UNREACH_HOST_PROHIB },
	{ "net-tos",		ICMP_UNREACH,	ICMP_UNREACH_TOSNET },
	{ "host-tos",		ICMP_UNREACH,	ICMP_UNREACH_TOSHOST },
	{ "filter-prohib",	ICMP_UNREACH,	ICMP_UNREACH_FILTER_PROHIB },
	{ "host-preced",	ICMP_UNREACH,	ICMP_UNREACH_HOST_PRECEDENCE },
	{ "cutoff-preced",	ICMP_UNREACH,	ICMP_UNREACH_PRECEDENCE_CUTOFF },
	{ "redir-net",		ICMP_REDIRECT,	ICMP_REDIRECT_NET },
	{ "redir-host",		ICMP_REDIRECT,	ICMP_REDIRECT_HOST },
	{ "redir-tos-net",	ICMP_REDIRECT,	ICMP_REDIRECT_TOSNET },
	{ "redir-tos-host",	ICMP_REDIRECT,	ICMP_REDIRECT_TOSHOST },
	{ "normal-adv",		ICMP_ROUTERADVERT, ICMP_ROUTERADVERT_NORMAL },
	{ "common-adv",		ICMP_ROUTERADVERT, ICMP_ROUTERADVERT_NOROUTE_COMMON },
	{ "transit",		ICMP_TIMXCEED,	ICMP_TIMXCEED_INTRANS },
	{ "reassemb",		ICMP_TIMXCEED,	ICMP_TIMXCEED_REASS },
	{ "badhead",		ICMP_PARAMPROB,	ICMP_PARAMPROB_ERRATPTR },
	{ "optmiss",		ICMP_PARAMPROB,	ICMP_PARAMPROB_OPTABSENT },
	{ "badlen",		ICMP_PARAMPROB,	ICMP_PARAMPROB_LENGTH },
	{ "unknown-ind",	ICMP_PHOTURIS,	ICMP_PHOTURIS_UNKNOWN_INDEX },
	{ "auth-fail",		ICMP_PHOTURIS,	ICMP_PHOTURIS_AUTH_FAILED },
	{ "decrypt-fail",	ICMP_PHOTURIS,	ICMP_PHOTURIS_DECRYPT_FAILED },
};

static const struct icmpcodeent icmp6_code[] = {
	{ "admin-unr", ICMP6_DST_UNREACH, ICMP6_DST_UNREACH_ADMIN },
	{ "noroute-unr", ICMP6_DST_UNREACH, ICMP6_DST_UNREACH_NOROUTE },
	{ "beyond-unr", ICMP6_DST_UNREACH, ICMP6_DST_UNREACH_BEYONDSCOPE },
	{ "addr-unr", ICMP6_DST_UNREACH, ICMP6_DST_UNREACH_ADDR },
	{ "port-unr", ICMP6_DST_UNREACH, ICMP6_DST_UNREACH_NOPORT },
	{ "transit", ICMP6_TIME_EXCEEDED, ICMP6_TIME_EXCEED_TRANSIT },
	{ "reassemb", ICMP6_TIME_EXCEEDED, ICMP6_TIME_EXCEED_REASSEMBLY },
	{ "badhead", ICMP6_PARAM_PROB, ICMP6_PARAMPROB_HEADER },
	{ "nxthdr", ICMP6_PARAM_PROB, ICMP6_PARAMPROB_NEXTHEADER },
	{ "redironlink", ND_REDIRECT, ND_REDIRECT_ONLINK },
	{ "redirrouter", ND_REDIRECT, ND_REDIRECT_ROUTER },
};

static int
geticmptypebyname(char *w, uint8_t aid)
{
	size_t	i;

	switch (aid) {
	case AID_INET:
		for (i = 0; i < nitems(icmp_type); i++) {
			if (!strcmp(w, icmp_type[i].name))
				return (icmp_type[i].type);
		}
		break;
	case AID_INET6:
		for (i = 0; i < nitems(icmp6_type); i++) {
			if (!strcmp(w, icmp6_type[i].name))
				return (icmp6_type[i].type);
		}
		break;
	}
	return -1;
}

static int
geticmpcodebyname(u_long type, char *w, uint8_t aid)
{
	size_t	i;

	switch (aid) {
	case AID_INET:
		for (i = 0; i < nitems(icmp_code); i++) {
			if (type == icmp_code[i].type &&
			    !strcmp(w, icmp_code[i].name))
				return (icmp_code[i].code);
		}
		break;
	case AID_INET6:
		for (i = 0; i < nitems(icmp6_code); i++) {
			if (type == icmp6_code[i].type &&
			    !strcmp(w, icmp6_code[i].name))
				return (icmp6_code[i].code);
		}
		break;
	}
	return -1;
}

static int
merge_auth_conf(struct auth_config *to, struct auth_config *from)
{
	if (to->method != 0) {
		/* extra magic for manual ipsec rules */
		if (to->method == from->method &&
		    (to->method == AUTH_IPSEC_MANUAL_ESP ||
		    to->method == AUTH_IPSEC_MANUAL_AH)) {
			if (to->spi_in == 0 && from->spi_in != 0) {
				to->spi_in = from->spi_in;
				to->auth_alg_in = from->auth_alg_in;
				to->enc_alg_in = from->enc_alg_in;
				memcpy(to->enc_key_in, from->enc_key_in,
				    sizeof(to->enc_key_in));
				to->enc_keylen_in = from->enc_keylen_in;
				to->auth_keylen_in = from->auth_keylen_in;
				return 1;
			} else if (to->spi_out == 0 && from->spi_out != 0) {
				to->spi_out = from->spi_out;
				to->auth_alg_out = from->auth_alg_out;
				to->enc_alg_out = from->enc_alg_out;
				memcpy(to->enc_key_out, from->enc_key_out,
				    sizeof(to->enc_key_out));
				to->enc_keylen_out = from->enc_keylen_out;
				to->auth_keylen_out = from->auth_keylen_out;
				return 1;
			}
		}
		yyerror("auth method cannot be redefined");
		return 0;
	}
	*to = *from;
	return 1;
}
#line 4703 "parse.c"

/* For use in generated program */
#define yydepth (int)(yystack.s_mark - yystack.s_base)
#if YYBTYACC
#define yytrial (yyps->save)
#endif /* YYBTYACC */

#if YYDEBUG
#include <stdio.h>	/* needed for printf */
#endif

#include <stdlib.h>	/* needed for malloc, etc */
#include <string.h>	/* needed for memset */

/* allocate initial stack or double stack size, up to YYMAXDEPTH */
static int yygrowstack(YYSTACKDATA *data)
{
    int i;
    unsigned newsize;
    YYINT *newss;
    YYSTYPE *newvs;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    YYLTYPE *newps;
#endif

    if ((newsize = data->stacksize) == 0)
        newsize = YYINITSTACKSIZE;
    else if (newsize >= YYMAXDEPTH)
        return YYENOMEM;
    else if ((newsize *= 2) > YYMAXDEPTH)
        newsize = YYMAXDEPTH;

    i = (int) (data->s_mark - data->s_base);
    newss = (YYINT *)realloc(data->s_base, newsize * sizeof(*newss));
    if (newss == NULL)
        return YYENOMEM;

    data->s_base = newss;
    data->s_mark = newss + i;

    newvs = (YYSTYPE *)realloc(data->l_base, newsize * sizeof(*newvs));
    if (newvs == NULL)
        return YYENOMEM;

    data->l_base = newvs;
    data->l_mark = newvs + i;

#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    newps = (YYLTYPE *)realloc(data->p_base, newsize * sizeof(*newps));
    if (newps == NULL)
        return YYENOMEM;

    data->p_base = newps;
    data->p_mark = newps + i;
#endif

    data->stacksize = newsize;
    data->s_last = data->s_base + newsize - 1;

#if YYDEBUG
    if (yydebug)
        fprintf(stderr, "%sdebug: stack size increased to %d\n", YYPREFIX, newsize);
#endif
    return 0;
}

#if YYPURE || defined(YY_NO_LEAKS)
static void yyfreestack(YYSTACKDATA *data)
{
    free(data->s_base);
    free(data->l_base);
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    free(data->p_base);
#endif
    memset(data, 0, sizeof(*data));
}
#else
#define yyfreestack(data) /* nothing */
#endif /* YYPURE || defined(YY_NO_LEAKS) */
#if YYBTYACC

static YYParseState *
yyNewState(unsigned size)
{
    YYParseState *p = (YYParseState *) malloc(sizeof(YYParseState));
    if (p == NULL) return NULL;

    p->yystack.stacksize = size;
    if (size == 0)
    {
        p->yystack.s_base = NULL;
        p->yystack.l_base = NULL;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        p->yystack.p_base = NULL;
#endif
        return p;
    }
    p->yystack.s_base    = (YYINT *) malloc(size * sizeof(YYINT));
    if (p->yystack.s_base == NULL) return NULL;
    p->yystack.l_base    = (YYSTYPE *) malloc(size * sizeof(YYSTYPE));
    if (p->yystack.l_base == NULL) return NULL;
    memset(p->yystack.l_base, 0, size * sizeof(YYSTYPE));
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    p->yystack.p_base    = (YYLTYPE *) malloc(size * sizeof(YYLTYPE));
    if (p->yystack.p_base == NULL) return NULL;
    memset(p->yystack.p_base, 0, size * sizeof(YYLTYPE));
#endif

    return p;
}

static void
yyFreeState(YYParseState *p)
{
    yyfreestack(&p->yystack);
    free(p);
}
#endif /* YYBTYACC */

#define YYABORT  goto yyabort
#define YYREJECT goto yyabort
#define YYACCEPT goto yyaccept
#define YYERROR  goto yyerrlab
#if YYBTYACC
#define YYVALID        do { if (yyps->save)            goto yyvalid; } while(0)
#define YYVALID_NESTED do { if (yyps->save && \
                                yyps->save->save == 0) goto yyvalid; } while(0)
#endif /* YYBTYACC */

int
YYPARSE_DECL()
{
    int yym, yyn, yystate, yyresult;
#if YYBTYACC
    int yynewerrflag;
    YYParseState *yyerrctx = NULL;
#endif /* YYBTYACC */
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    YYLTYPE  yyerror_loc_range[3]; /* position of error start/end (0 unused) */
#endif
#if YYDEBUG
    const char *yys;

    if ((yys = getenv("YYDEBUG")) != NULL)
    {
        yyn = *yys;
        if (yyn >= '0' && yyn <= '9')
            yydebug = yyn - '0';
    }
    if (yydebug)
        fprintf(stderr, "%sdebug[<# of symbols on state stack>]\n", YYPREFIX);
#endif
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    memset(yyerror_loc_range, 0, sizeof(yyerror_loc_range));
#endif

#if YYBTYACC
    yyps = yyNewState(0); if (yyps == NULL) goto yyenomem;
    yyps->save = NULL;
#endif /* YYBTYACC */
    yym = 0;
    /* yyn is set below */
    yynerrs = 0;
    yyerrflag = 0;
    yychar = YYEMPTY;
    yystate = 0;

#if YYPURE
    memset(&yystack, 0, sizeof(yystack));
#endif

    if (yystack.s_base == NULL && yygrowstack(&yystack) == YYENOMEM) goto yyoverflow;
    yystack.s_mark = yystack.s_base;
    yystack.l_mark = yystack.l_base;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    yystack.p_mark = yystack.p_base;
#endif
    yystate = 0;
    *yystack.s_mark = 0;

yyloop:
    if ((yyn = yydefred[yystate]) != 0) goto yyreduce;
    if (yychar < 0)
    {
#if YYBTYACC
        do {
        if (yylvp < yylve)
        {
            /* we're currently re-reading tokens */
            yylval = *yylvp++;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            yylloc = *yylpp++;
#endif
            yychar = *yylexp++;
            break;
        }
        if (yyps->save)
        {
            /* in trial mode; save scanner results for future parse attempts */
            if (yylvp == yylvlim)
            {   /* Enlarge lexical value queue */
                size_t p = (size_t) (yylvp - yylvals);
                size_t s = (size_t) (yylvlim - yylvals);

                s += YYLVQUEUEGROWTH;
                if ((yylexemes = (YYINT *)realloc(yylexemes, s * sizeof(YYINT))) == NULL) goto yyenomem;
                if ((yylvals   = (YYSTYPE *)realloc(yylvals, s * sizeof(YYSTYPE))) == NULL) goto yyenomem;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                if ((yylpsns   = (YYLTYPE *)realloc(yylpsns, s * sizeof(YYLTYPE))) == NULL) goto yyenomem;
#endif
                yylvp   = yylve = yylvals + p;
                yylvlim = yylvals + s;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                yylpp   = yylpe = yylpsns + p;
                yylplim = yylpsns + s;
#endif
                yylexp  = yylexemes + p;
            }
            *yylexp = (YYINT) YYLEX;
            *yylvp++ = yylval;
            yylve++;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            *yylpp++ = yylloc;
            yylpe++;
#endif
            yychar = *yylexp++;
            break;
        }
        /* normal operation, no conflict encountered */
#endif /* YYBTYACC */
        yychar = YYLEX;
#if YYBTYACC
        } while (0);
#endif /* YYBTYACC */
        if (yychar < 0) yychar = YYEOF;
#if YYDEBUG
        if (yydebug)
        {
            if ((yys = yyname[YYTRANSLATE(yychar)]) == NULL) yys = yyname[YYUNDFTOKEN];
            fprintf(stderr, "%s[%d]: state %d, reading token %d (%s)",
                            YYDEBUGSTR, yydepth, yystate, yychar, yys);
#ifdef YYSTYPE_TOSTRING
#if YYBTYACC
            if (!yytrial)
#endif /* YYBTYACC */
                fprintf(stderr, " <%s>", YYSTYPE_TOSTRING(yychar, yylval));
#endif
            fputc('\n', stderr);
        }
#endif
    }
#if YYBTYACC

    /* Do we have a conflict? */
    if (((yyn = yycindex[yystate]) != 0) && (yyn += yychar) >= 0 &&
        yyn <= YYTABLESIZE && yycheck[yyn] == (YYINT) yychar)
    {
        YYINT ctry;

        if (yypath)
        {
            YYParseState *save;
#if YYDEBUG
            if (yydebug)
                fprintf(stderr, "%s[%d]: CONFLICT in state %d: following successful trial parse\n",
                                YYDEBUGSTR, yydepth, yystate);
#endif
            /* Switch to the next conflict context */
            save = yypath;
            yypath = save->save;
            save->save = NULL;
            ctry = save->ctry;
            if (save->state != yystate) YYABORT;
            yyFreeState(save);

        }
        else
        {

            /* Unresolved conflict - start/continue trial parse */
            YYParseState *save;
#if YYDEBUG
            if (yydebug)
            {
                fprintf(stderr, "%s[%d]: CONFLICT in state %d. ", YYDEBUGSTR, yydepth, yystate);
                if (yyps->save)
                    fputs("ALREADY in conflict, continuing trial parse.\n", stderr);
                else
                    fputs("Starting trial parse.\n", stderr);
            }
#endif
            save                  = yyNewState((unsigned)(yystack.s_mark - yystack.s_base + 1));
            if (save == NULL) goto yyenomem;
            save->save            = yyps->save;
            save->state           = yystate;
            save->errflag         = yyerrflag;
            save->yystack.s_mark  = save->yystack.s_base + (yystack.s_mark - yystack.s_base);
            memcpy (save->yystack.s_base, yystack.s_base, (size_t) (yystack.s_mark - yystack.s_base + 1) * sizeof(YYINT));
            save->yystack.l_mark  = save->yystack.l_base + (yystack.l_mark - yystack.l_base);
            memcpy (save->yystack.l_base, yystack.l_base, (size_t) (yystack.l_mark - yystack.l_base + 1) * sizeof(YYSTYPE));
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            save->yystack.p_mark  = save->yystack.p_base + (yystack.p_mark - yystack.p_base);
            memcpy (save->yystack.p_base, yystack.p_base, (size_t) (yystack.p_mark - yystack.p_base + 1) * sizeof(YYLTYPE));
#endif
            ctry                  = yytable[yyn];
            if (yyctable[ctry] == -1)
            {
#if YYDEBUG
                if (yydebug && yychar >= YYEOF)
                    fprintf(stderr, "%s[%d]: backtracking 1 token\n", YYDEBUGSTR, yydepth);
#endif
                ctry++;
            }
            save->ctry = ctry;
            if (yyps->save == NULL)
            {
                /* If this is a first conflict in the stack, start saving lexemes */
                if (!yylexemes)
                {
                    yylexemes = (YYINT *) malloc((YYLVQUEUEGROWTH) * sizeof(YYINT));
                    if (yylexemes == NULL) goto yyenomem;
                    yylvals   = (YYSTYPE *) malloc((YYLVQUEUEGROWTH) * sizeof(YYSTYPE));
                    if (yylvals == NULL) goto yyenomem;
                    yylvlim   = yylvals + YYLVQUEUEGROWTH;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                    yylpsns   = (YYLTYPE *) malloc((YYLVQUEUEGROWTH) * sizeof(YYLTYPE));
                    if (yylpsns == NULL) goto yyenomem;
                    yylplim   = yylpsns + YYLVQUEUEGROWTH;
#endif
                }
                if (yylvp == yylve)
                {
                    yylvp  = yylve = yylvals;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                    yylpp  = yylpe = yylpsns;
#endif
                    yylexp = yylexemes;
                    if (yychar >= YYEOF)
                    {
                        *yylve++ = yylval;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                        *yylpe++ = yylloc;
#endif
                        *yylexp  = (YYINT) yychar;
                        yychar   = YYEMPTY;
                    }
                }
            }
            if (yychar >= YYEOF)
            {
                yylvp--;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                yylpp--;
#endif
                yylexp--;
                yychar = YYEMPTY;
            }
            save->lexeme = (int) (yylvp - yylvals);
            yyps->save   = save;
        }
        if (yytable[yyn] == ctry)
        {
#if YYDEBUG
            if (yydebug)
                fprintf(stderr, "%s[%d]: state %d, shifting to state %d\n",
                                YYDEBUGSTR, yydepth, yystate, yyctable[ctry]);
#endif
            if (yychar < 0)
            {
                yylvp++;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                yylpp++;
#endif
                yylexp++;
            }
            if (yystack.s_mark >= yystack.s_last && yygrowstack(&yystack) == YYENOMEM)
                goto yyoverflow;
            yystate = yyctable[ctry];
            *++yystack.s_mark = (YYINT) yystate;
            *++yystack.l_mark = yylval;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            *++yystack.p_mark = yylloc;
#endif
            yychar  = YYEMPTY;
            if (yyerrflag > 0) --yyerrflag;
            goto yyloop;
        }
        else
        {
            yyn = yyctable[ctry];
            goto yyreduce;
        }
    } /* End of code dealing with conflicts */
#endif /* YYBTYACC */
    if (((yyn = yysindex[yystate]) != 0) && (yyn += yychar) >= 0 &&
            yyn <= YYTABLESIZE && yycheck[yyn] == (YYINT) yychar)
    {
#if YYDEBUG
        if (yydebug)
            fprintf(stderr, "%s[%d]: state %d, shifting to state %d\n",
                            YYDEBUGSTR, yydepth, yystate, yytable[yyn]);
#endif
        if (yystack.s_mark >= yystack.s_last && yygrowstack(&yystack) == YYENOMEM) goto yyoverflow;
        yystate = yytable[yyn];
        *++yystack.s_mark = yytable[yyn];
        *++yystack.l_mark = yylval;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        *++yystack.p_mark = yylloc;
#endif
        yychar = YYEMPTY;
        if (yyerrflag > 0)  --yyerrflag;
        goto yyloop;
    }
    if (((yyn = yyrindex[yystate]) != 0) && (yyn += yychar) >= 0 &&
            yyn <= YYTABLESIZE && yycheck[yyn] == (YYINT) yychar)
    {
        yyn = yytable[yyn];
        goto yyreduce;
    }
    if (yyerrflag != 0) goto yyinrecovery;
#if YYBTYACC

    yynewerrflag = 1;
    goto yyerrhandler;
    goto yyerrlab; /* redundant goto avoids 'unused label' warning */

yyerrlab:
    /* explicit YYERROR from an action -- pop the rhs of the rule reduced
     * before looking for error recovery */
    yystack.s_mark -= yym;
    yystate = *yystack.s_mark;
    yystack.l_mark -= yym;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    yystack.p_mark -= yym;
#endif

    yynewerrflag = 0;
yyerrhandler:
    while (yyps->save)
    {
        int ctry;
        YYParseState *save = yyps->save;
#if YYDEBUG
        if (yydebug)
            fprintf(stderr, "%s[%d]: ERROR in state %d, CONFLICT BACKTRACKING to state %d, %d tokens\n",
                            YYDEBUGSTR, yydepth, yystate, yyps->save->state,
                    (int)(yylvp - yylvals - yyps->save->lexeme));
#endif
        /* Memorize most forward-looking error state in case it's really an error. */
        if (yyerrctx == NULL || yyerrctx->lexeme < yylvp - yylvals)
        {
            /* Free old saved error context state */
            if (yyerrctx) yyFreeState(yyerrctx);
            /* Create and fill out new saved error context state */
            yyerrctx                 = yyNewState((unsigned)(yystack.s_mark - yystack.s_base + 1));
            if (yyerrctx == NULL) goto yyenomem;
            yyerrctx->save           = yyps->save;
            yyerrctx->state          = yystate;
            yyerrctx->errflag        = yyerrflag;
            yyerrctx->yystack.s_mark = yyerrctx->yystack.s_base + (yystack.s_mark - yystack.s_base);
            memcpy (yyerrctx->yystack.s_base, yystack.s_base, (size_t) (yystack.s_mark - yystack.s_base + 1) * sizeof(YYINT));
            yyerrctx->yystack.l_mark = yyerrctx->yystack.l_base + (yystack.l_mark - yystack.l_base);
            memcpy (yyerrctx->yystack.l_base, yystack.l_base, (size_t) (yystack.l_mark - yystack.l_base + 1) * sizeof(YYSTYPE));
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            yyerrctx->yystack.p_mark = yyerrctx->yystack.p_base + (yystack.p_mark - yystack.p_base);
            memcpy (yyerrctx->yystack.p_base, yystack.p_base, (size_t) (yystack.p_mark - yystack.p_base + 1) * sizeof(YYLTYPE));
#endif
            yyerrctx->lexeme         = (int) (yylvp - yylvals);
        }
        yylvp          = yylvals   + save->lexeme;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        yylpp          = yylpsns   + save->lexeme;
#endif
        yylexp         = yylexemes + save->lexeme;
        yychar         = YYEMPTY;
        yystack.s_mark = yystack.s_base + (save->yystack.s_mark - save->yystack.s_base);
        memcpy (yystack.s_base, save->yystack.s_base, (size_t) (yystack.s_mark - yystack.s_base + 1) * sizeof(YYINT));
        yystack.l_mark = yystack.l_base + (save->yystack.l_mark - save->yystack.l_base);
        memcpy (yystack.l_base, save->yystack.l_base, (size_t) (yystack.l_mark - yystack.l_base + 1) * sizeof(YYSTYPE));
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        yystack.p_mark = yystack.p_base + (save->yystack.p_mark - save->yystack.p_base);
        memcpy (yystack.p_base, save->yystack.p_base, (size_t) (yystack.p_mark - yystack.p_base + 1) * sizeof(YYLTYPE));
#endif
        ctry           = ++save->ctry;
        yystate        = save->state;
        /* We tried shift, try reduce now */
        if ((yyn = yyctable[ctry]) >= 0) goto yyreduce;
        yyps->save     = save->save;
        save->save     = NULL;
        yyFreeState(save);

        /* Nothing left on the stack -- error */
        if (!yyps->save)
        {
#if YYDEBUG
            if (yydebug)
                fprintf(stderr, "%sdebug[%d,trial]: trial parse FAILED, entering ERROR mode\n",
                                YYPREFIX, yydepth);
#endif
            /* Restore state as it was in the most forward-advanced error */
            yylvp          = yylvals   + yyerrctx->lexeme;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            yylpp          = yylpsns   + yyerrctx->lexeme;
#endif
            yylexp         = yylexemes + yyerrctx->lexeme;
            yychar         = yylexp[-1];
            yylval         = yylvp[-1];
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            yylloc         = yylpp[-1];
#endif
            yystack.s_mark = yystack.s_base + (yyerrctx->yystack.s_mark - yyerrctx->yystack.s_base);
            memcpy (yystack.s_base, yyerrctx->yystack.s_base, (size_t) (yystack.s_mark - yystack.s_base + 1) * sizeof(YYINT));
            yystack.l_mark = yystack.l_base + (yyerrctx->yystack.l_mark - yyerrctx->yystack.l_base);
            memcpy (yystack.l_base, yyerrctx->yystack.l_base, (size_t) (yystack.l_mark - yystack.l_base + 1) * sizeof(YYSTYPE));
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            yystack.p_mark = yystack.p_base + (yyerrctx->yystack.p_mark - yyerrctx->yystack.p_base);
            memcpy (yystack.p_base, yyerrctx->yystack.p_base, (size_t) (yystack.p_mark - yystack.p_base + 1) * sizeof(YYLTYPE));
#endif
            yystate        = yyerrctx->state;
            yyFreeState(yyerrctx);
            yyerrctx       = NULL;
        }
        yynewerrflag = 1;
    }
    if (yynewerrflag == 0) goto yyinrecovery;
#endif /* YYBTYACC */

    YYERROR_CALL("syntax error");
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    yyerror_loc_range[1] = yylloc; /* lookahead position is error start position */
#endif

#if !YYBTYACC
    goto yyerrlab; /* redundant goto avoids 'unused label' warning */
yyerrlab:
#endif
    ++yynerrs;

yyinrecovery:
    if (yyerrflag < 3)
    {
        yyerrflag = 3;
        for (;;)
        {
            if (((yyn = yysindex[*yystack.s_mark]) != 0) && (yyn += YYERRCODE) >= 0 &&
                    yyn <= YYTABLESIZE && yycheck[yyn] == (YYINT) YYERRCODE)
            {
#if YYDEBUG
                if (yydebug)
                    fprintf(stderr, "%s[%d]: state %d, error recovery shifting to state %d\n",
                                    YYDEBUGSTR, yydepth, *yystack.s_mark, yytable[yyn]);
#endif
                if (yystack.s_mark >= yystack.s_last && yygrowstack(&yystack) == YYENOMEM) goto yyoverflow;
                yystate = yytable[yyn];
                *++yystack.s_mark = yytable[yyn];
                *++yystack.l_mark = yylval;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                /* lookahead position is error end position */
                yyerror_loc_range[2] = yylloc;
                YYLLOC_DEFAULT(yyloc, yyerror_loc_range, 2); /* position of error span */
                *++yystack.p_mark = yyloc;
#endif
                goto yyloop;
            }
            else
            {
#if YYDEBUG
                if (yydebug)
                    fprintf(stderr, "%s[%d]: error recovery discarding state %d\n",
                                    YYDEBUGSTR, yydepth, *yystack.s_mark);
#endif
                if (yystack.s_mark <= yystack.s_base) goto yyabort;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                /* the current TOS position is the error start position */
                yyerror_loc_range[1] = *yystack.p_mark;
#endif
#if defined(YYDESTRUCT_CALL)
#if YYBTYACC
                if (!yytrial)
#endif /* YYBTYACC */
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                    YYDESTRUCT_CALL("error: discarding state",
                                    yystos[*yystack.s_mark], yystack.l_mark, yystack.p_mark);
#else
                    YYDESTRUCT_CALL("error: discarding state",
                                    yystos[*yystack.s_mark], yystack.l_mark);
#endif /* defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED) */
#endif /* defined(YYDESTRUCT_CALL) */
                --yystack.s_mark;
                --yystack.l_mark;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                --yystack.p_mark;
#endif
            }
        }
    }
    else
    {
        if (yychar == YYEOF) goto yyabort;
#if YYDEBUG
        if (yydebug)
        {
            if ((yys = yyname[YYTRANSLATE(yychar)]) == NULL) yys = yyname[YYUNDFTOKEN];
            fprintf(stderr, "%s[%d]: state %d, error recovery discarding token %d (%s)\n",
                            YYDEBUGSTR, yydepth, yystate, yychar, yys);
        }
#endif
#if defined(YYDESTRUCT_CALL)
#if YYBTYACC
        if (!yytrial)
#endif /* YYBTYACC */
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
            YYDESTRUCT_CALL("error: discarding token", yychar, &yylval, &yylloc);
#else
            YYDESTRUCT_CALL("error: discarding token", yychar, &yylval);
#endif /* defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED) */
#endif /* defined(YYDESTRUCT_CALL) */
        yychar = YYEMPTY;
        goto yyloop;
    }

yyreduce:
    yym = yylen[yyn];
#if YYDEBUG
    if (yydebug)
    {
        fprintf(stderr, "%s[%d]: state %d, reducing by rule %d (%s)",
                        YYDEBUGSTR, yydepth, yystate, yyn, yyrule[yyn]);
#ifdef YYSTYPE_TOSTRING
#if YYBTYACC
        if (!yytrial)
#endif /* YYBTYACC */
            if (yym > 0)
            {
                int i;
                fputc('<', stderr);
                for (i = yym; i > 0; i--)
                {
                    if (i != yym) fputs(", ", stderr);
                    fputs(YYSTYPE_TOSTRING(yystos[yystack.s_mark[1-i]],
                                           yystack.l_mark[1-i]), stderr);
                }
                fputc('>', stderr);
            }
#endif
        fputc('\n', stderr);
    }
#endif
    if (yym > 0)
        yyval = yystack.l_mark[1-yym];
    else
        memset(&yyval, 0, sizeof yyval);
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)

    /* Perform position reduction */
    memset(&yyloc, 0, sizeof(yyloc));
#if YYBTYACC
    if (!yytrial)
#endif /* YYBTYACC */
    {
        YYLLOC_DEFAULT(yyloc, &yystack.p_mark[-yym], yym);
        /* just in case YYERROR is invoked within the action, save
           the start of the rhs as the error start position */
        yyerror_loc_range[1] = yystack.p_mark[1-yym];
    }
#endif

    switch (yyn)
    {
case 20:
#line 323 "parse.y"
	{ file->errors++; }
#line 5376 "parse.c"
break;
case 21:
#line 326 "parse.y"
	{
			/*
			 * According to iana 65535 and 4294967295 are reserved
			 * but enforcing this is not duty of the parser.
			 */
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > UINT_MAX) {
				yyerror("AS too big: max %u", UINT_MAX);
				YYERROR;
			}
		}
#line 5390 "parse.c"
break;
case 22:
#line 337 "parse.y"
	{
			const char	*errstr;
			char		*dot;
			uint32_t	 uvalh = 0, uval;

			if ((dot = strchr(yystack.l_mark[0].v.string, '.')) != NULL) {
				*dot++ = '\0';
				uvalh = strtonum(yystack.l_mark[0].v.string, 0, USHRT_MAX, &errstr);
				if (errstr) {
					yyerror("number %s is %s", yystack.l_mark[0].v.string, errstr);
					free(yystack.l_mark[0].v.string);
					YYERROR;
				}
				uval = strtonum(dot, 0, USHRT_MAX, &errstr);
				if (errstr) {
					yyerror("number %s is %s", dot, errstr);
					free(yystack.l_mark[0].v.string);
					YYERROR;
				}
				free(yystack.l_mark[0].v.string);
			} else {
				yyerror("AS %s is bad", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			if (uvalh == 0 && (uval == AS_TRANS || uval == 0)) {
				yyerror("AS %u is reserved and may not be used",
				    uval);
				YYERROR;
			}
			yyval.v.number = uval | (uvalh << 16);
		}
#line 5426 "parse.c"
break;
case 23:
#line 369 "parse.y"
	{
			if (yystack.l_mark[0].v.number == AS_TRANS || yystack.l_mark[0].v.number == 0) {
				yyerror("AS %u is reserved and may not be used",
				    (uint32_t)yystack.l_mark[0].v.number);
				YYERROR;
			}
			yyval.v.number = yystack.l_mark[0].v.number;
		}
#line 5438 "parse.c"
break;
case 24:
#line 379 "parse.y"
	{
			const char	*errstr;
			char		*dot;
			uint32_t	 uvalh = 0, uval;

			if ((dot = strchr(yystack.l_mark[0].v.string, '.')) != NULL) {
				*dot++ = '\0';
				uvalh = strtonum(yystack.l_mark[0].v.string, 0, USHRT_MAX, &errstr);
				if (errstr) {
					yyerror("number %s is %s", yystack.l_mark[0].v.string, errstr);
					free(yystack.l_mark[0].v.string);
					YYERROR;
				}
				uval = strtonum(dot, 0, USHRT_MAX, &errstr);
				if (errstr) {
					yyerror("number %s is %s", dot, errstr);
					free(yystack.l_mark[0].v.string);
					YYERROR;
				}
				free(yystack.l_mark[0].v.string);
			} else {
				yyerror("AS %s is bad", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			yyval.v.number = uval | (uvalh << 16);
		}
#line 5469 "parse.c"
break;
case 25:
#line 406 "parse.y"
	{
			yyval.v.number = yystack.l_mark[0].v.number;
		}
#line 5476 "parse.c"
break;
case 26:
#line 411 "parse.y"
	{
			if (asprintf(&yyval.v.string, "%s %s", yystack.l_mark[-1].v.string, yystack.l_mark[0].v.string) == -1)
				fatal("string: asprintf");
			free(yystack.l_mark[-1].v.string);
			free(yystack.l_mark[0].v.string);
		}
#line 5486 "parse.c"
break;
case 28:
#line 420 "parse.y"
	{
			if (!strcmp(yystack.l_mark[0].v.string, "yes"))
				yyval.v.number = 1;
			else if (!strcmp(yystack.l_mark[0].v.string, "no"))
				yyval.v.number = 0;
			else {
				yyerror("syntax error, "
				    "either yes or no expected");
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 5503 "parse.c"
break;
case 29:
#line 435 "parse.y"
	{
			char *s = yystack.l_mark[-2].v.string;
			if (strlen(yystack.l_mark[-2].v.string) >= MACRO_NAME_LEN) {
				yyerror("macro name to long, max %d characters",
				    MACRO_NAME_LEN - 1);
				free(yystack.l_mark[-2].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			do {
				if (isalnum((unsigned char)*s) || *s == '_')
					continue;
				yyerror("macro name can only contain "
					    "alphanumerics and '_'");
				free(yystack.l_mark[-2].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			} while (*++s);

			if (cmd_opts & BGPD_OPT_VERBOSE)
				printf("%s = \"%s\"\n", yystack.l_mark[-2].v.string, yystack.l_mark[0].v.string);
			if (symset(yystack.l_mark[-2].v.string, yystack.l_mark[0].v.string, 0) == -1)
				fatal("cannot store variable");
			free(yystack.l_mark[-2].v.string);
			free(yystack.l_mark[0].v.string);
		}
#line 5533 "parse.c"
break;
case 30:
#line 463 "parse.y"
	{
			struct file	*nfile;

			if ((nfile = pushfile(yystack.l_mark[0].v.string, 1)) == NULL) {
				yyerror("failed to include file %s", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);

			file = nfile;
			lungetc('\n');
		}
#line 5550 "parse.c"
break;
case 31:
#line 478 "parse.y"
	{
			if (strlen(yystack.l_mark[-2].v.string) >= SET_NAME_LEN) {
				yyerror("as-set name %s too long", yystack.l_mark[-2].v.string);
				free(yystack.l_mark[-2].v.string);
				YYERROR;
			}
			if (new_as_set(yystack.l_mark[-2].v.string) != 0) {
				free(yystack.l_mark[-2].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-2].v.string);
		}
#line 5566 "parse.c"
break;
case 32:
#line 489 "parse.y"
	{
			done_as_set();
		}
#line 5573 "parse.c"
break;
case 33:
#line 492 "parse.y"
	{
			if (new_as_set(yystack.l_mark[-3].v.string) != 0) {
				free(yystack.l_mark[-3].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-3].v.string);
		}
#line 5584 "parse.c"
break;
case 34:
#line 500 "parse.y"
	{ add_as_set(yystack.l_mark[0].v.number); }
#line 5589 "parse.c"
break;
case 35:
#line 501 "parse.y"
	{ add_as_set(yystack.l_mark[0].v.number); }
#line 5594 "parse.c"
break;
case 36:
#line 503 "parse.y"
	{
			if ((curpset = new_prefix_set(yystack.l_mark[-2].v.string, 0)) == NULL) {
				free(yystack.l_mark[-2].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-2].v.string);
		}
#line 5605 "parse.c"
break;
case 37:
#line 509 "parse.y"
	{
			SIMPLEQ_INSERT_TAIL(&conf->prefixsets, curpset, entry);
			curpset = NULL;
		}
#line 5613 "parse.c"
break;
case 38:
#line 513 "parse.y"
	{
			if ((curpset = new_prefix_set(yystack.l_mark[-3].v.string, 0)) == NULL) {
				free(yystack.l_mark[-3].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-3].v.string);
			SIMPLEQ_INSERT_TAIL(&conf->prefixsets, curpset, entry);
			curpset = NULL;
		}
#line 5626 "parse.c"
break;
case 39:
#line 523 "parse.y"
	{
			struct prefixset_item	*psi;
			if (yystack.l_mark[0].v.prefixset_item->p.op != OP_NONE)
				curpset->sflags |= PREFIXSET_FLAG_OPS;
			psi = RB_INSERT(prefixset_tree, &curpset->psitems, yystack.l_mark[0].v.prefixset_item);
			if (psi != NULL) {
				if (cmd_opts & BGPD_OPT_VERBOSE2)
					log_warnx("warning: duplicate entry in "
					    "prefixset \"%s\" for %s/%u",
					    curpset->name,
					    log_addr(&yystack.l_mark[0].v.prefixset_item->p.addr), yystack.l_mark[0].v.prefixset_item->p.len);
				free(yystack.l_mark[0].v.prefixset_item);
			}
		}
#line 5644 "parse.c"
break;
case 40:
#line 537 "parse.y"
	{
			struct prefixset_item	*psi;
			if (yystack.l_mark[0].v.prefixset_item->p.op != OP_NONE)
				curpset->sflags |= PREFIXSET_FLAG_OPS;
			psi = RB_INSERT(prefixset_tree, &curpset->psitems, yystack.l_mark[0].v.prefixset_item);
			if (psi != NULL) {
				if (cmd_opts & BGPD_OPT_VERBOSE2)
					log_warnx("warning: duplicate entry in "
					    "prefixset \"%s\" for %s/%u",
					    curpset->name,
					    log_addr(&yystack.l_mark[0].v.prefixset_item->p.addr), yystack.l_mark[0].v.prefixset_item->p.len);
				free(yystack.l_mark[0].v.prefixset_item);
			}
		}
#line 5662 "parse.c"
break;
case 41:
#line 553 "parse.y"
	{
			if (yystack.l_mark[0].v.prefixlen.op != OP_NONE && yystack.l_mark[0].v.prefixlen.op != OP_RANGE) {
				yyerror("unsupported prefixlen operation in "
				    "prefix-set");
				YYERROR;
			}
			if ((yyval.v.prefixset_item = calloc(1, sizeof(*yyval.v.prefixset_item))) == NULL)
				fatal(NULL);
			memcpy(&yyval.v.prefixset_item->p.addr, &yystack.l_mark[-1].v.prefix.prefix, sizeof(yyval.v.prefixset_item->p.addr));
			yyval.v.prefixset_item->p.len = yystack.l_mark[-1].v.prefix.len;
			if (merge_prefixspec(&yyval.v.prefixset_item->p, &yystack.l_mark[0].v.prefixlen) == -1) {
				free(yyval.v.prefixset_item);
				YYERROR;
			}
		}
#line 5681 "parse.c"
break;
case 42:
#line 570 "parse.y"
	{
			curroatree = &conf->roa;
		}
#line 5688 "parse.c"
break;
case 43:
#line 572 "parse.y"
	{
			curroatree = NULL;
		}
#line 5695 "parse.c"
break;
case 45:
#line 578 "parse.y"
	{
			if ((curoset = new_prefix_set(yystack.l_mark[-2].v.string, 1)) == NULL) {
				free(yystack.l_mark[-2].v.string);
				YYERROR;
			}
			curroatree = &curoset->roaitems;
			noexpires = 1;
			free(yystack.l_mark[-2].v.string);
		}
#line 5708 "parse.c"
break;
case 46:
#line 586 "parse.y"
	{
			SIMPLEQ_INSERT_TAIL(&conf->originsets, curoset, entry);
			curoset = NULL;
			curroatree = NULL;
			noexpires = 0;
		}
#line 5718 "parse.c"
break;
case 47:
#line 592 "parse.y"
	{
			if ((curoset = new_prefix_set(yystack.l_mark[-3].v.string, 1)) == NULL) {
				free(yystack.l_mark[-3].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-3].v.string);
			SIMPLEQ_INSERT_TAIL(&conf->originsets, curoset, entry);
			curoset = NULL;
			curroatree = NULL;
		}
#line 5732 "parse.c"
break;
case 48:
#line 604 "parse.y"
	{
			yyval.v.number = 0;
		}
#line 5739 "parse.c"
break;
case 49:
#line 607 "parse.y"
	{
			if (noexpires) {
				yyerror("syntax error, expires not allowed");
				YYERROR;
			}
			yyval.v.number = yystack.l_mark[0].v.number;
		}
#line 5750 "parse.c"
break;
case 50:
#line 615 "parse.y"
	{
			if (yystack.l_mark[-3].v.prefixset_item->p.len_min != yystack.l_mark[-3].v.prefixset_item->p.len) {
				yyerror("unsupported prefixlen operation in "
				    "roa-set");
				free(yystack.l_mark[-3].v.prefixset_item);
				YYERROR;
			}
			add_roa_set(yystack.l_mark[-3].v.prefixset_item, yystack.l_mark[-1].v.number, yystack.l_mark[-3].v.prefixset_item->p.len_max, yystack.l_mark[0].v.number);
			free(yystack.l_mark[-3].v.prefixset_item);
		}
#line 5764 "parse.c"
break;
case 51:
#line 625 "parse.y"
	{
			if (yystack.l_mark[-3].v.prefixset_item->p.len_min != yystack.l_mark[-3].v.prefixset_item->p.len) {
				yyerror("unsupported prefixlen operation in "
				    "roa-set");
				free(yystack.l_mark[-3].v.prefixset_item);
				YYERROR;
			}
			add_roa_set(yystack.l_mark[-3].v.prefixset_item, yystack.l_mark[-1].v.number, yystack.l_mark[-3].v.prefixset_item->p.len_max, yystack.l_mark[0].v.number);
			free(yystack.l_mark[-3].v.prefixset_item);
		}
#line 5778 "parse.c"
break;
case 56:
#line 646 "parse.y"
	{
			int rv;
			struct aspa_tas_l *a, *n;

			rv = merge_aspa_set(yystack.l_mark[-7].v.number, yystack.l_mark[-2].v.aspa_elm, yystack.l_mark[-6].v.number);

			for (a = yystack.l_mark[-2].v.aspa_elm; a != NULL; a = n) {
				n = a->next;
				free(a);
			}

			if (rv == -1)
				YYERROR;
		}
#line 5796 "parse.c"
break;
case 57:
#line 662 "parse.y"
	{ yyval.v.aspa_elm = yystack.l_mark[0].v.aspa_elm; }
#line 5801 "parse.c"
break;
case 58:
#line 663 "parse.y"
	{
			yystack.l_mark[0].v.aspa_elm->next = yystack.l_mark[-2].v.aspa_elm;
			yystack.l_mark[0].v.aspa_elm->num = yystack.l_mark[-2].v.aspa_elm->num + 1;
			yyval.v.aspa_elm = yystack.l_mark[0].v.aspa_elm;
		}
#line 5810 "parse.c"
break;
case 59:
#line 670 "parse.y"
	{
			if ((yyval.v.aspa_elm = calloc(1, sizeof(*yyval.v.aspa_elm))) == NULL)
				fatal(NULL);
			yyval.v.aspa_elm->as = yystack.l_mark[0].v.number;
			yyval.v.aspa_elm->num = 1;
		}
#line 5820 "parse.c"
break;
case 60:
#line 676 "parse.y"
	{
			if ((yyval.v.aspa_elm = calloc(1, sizeof(*yyval.v.aspa_elm))) == NULL)
				fatal(NULL);
			yyval.v.aspa_elm->as = yystack.l_mark[-1].v.number;
			yyval.v.aspa_elm->num = 1;
		}
#line 5830 "parse.c"
break;
case 61:
#line 684 "parse.y"
	{
			currtr = get_rtr(&yystack.l_mark[0].v.addr);
			currtr->remote_port = RTR_PORT;
			if (insert_rtr(currtr) == -1) {
				free(currtr);
				YYERROR;
			}
			currtr = NULL;
		}
#line 5843 "parse.c"
break;
case 62:
#line 693 "parse.y"
	{
			currtr = get_rtr(&yystack.l_mark[0].v.addr);
			currtr->remote_port = RTR_PORT;
		}
#line 5851 "parse.c"
break;
case 63:
#line 696 "parse.y"
	{
			if (insert_rtr(currtr) == -1) {
				free(currtr);
				YYERROR;
			}
			currtr = NULL;
		}
#line 5862 "parse.c"
break;
case 66:
#line 709 "parse.y"
	{
			if (strlcpy(currtr->descr, yystack.l_mark[0].v.string,
			    sizeof(currtr->descr)) >=
			    sizeof(currtr->descr)) {
				yyerror("descr \"%s\" too long: max %zu",
				    yystack.l_mark[0].v.string, sizeof(currtr->descr) - 1);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 5877 "parse.c"
break;
case 67:
#line 720 "parse.y"
	{
			if (yystack.l_mark[0].v.addr.aid != currtr->remote_addr.aid) {
				yyerror("Bad address family %s for "
				    "local-addr", aid2str(yystack.l_mark[0].v.addr.aid));
				YYERROR;
			}
			currtr->local_addr = yystack.l_mark[0].v.addr;
		}
#line 5889 "parse.c"
break;
case 68:
#line 728 "parse.y"
	{
			currtr->remote_port = yystack.l_mark[0].v.number;
		}
#line 5896 "parse.c"
break;
case 69:
#line 731 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > RTR_MAX_VERSION) {
				yyerror("min-version must be between %u and %u",
				    0, RTR_MAX_VERSION);
				YYERROR;
			}
			currtr->min_version = yystack.l_mark[0].v.number;
		}
#line 5908 "parse.c"
break;
case 70:
#line 739 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 1 || yystack.l_mark[0].v.number > 255) {
				yyerror("priority must be between 1 and 255");
				YYERROR;
			}
			currtr->priority = yystack.l_mark[0].v.number;
		}
#line 5919 "parse.c"
break;
case 71:
#line 746 "parse.y"
	{
			if (merge_auth_conf(&currtr->auth, &yystack.l_mark[0].v.authconf) == 0)
				YYERROR;
		}
#line 5927 "parse.c"
break;
case 72:
#line 752 "parse.y"
	{
			conf->as = yystack.l_mark[0].v.number;
			if (yystack.l_mark[0].v.number > USHRT_MAX)
				conf->short_as = AS_TRANS;
			else
				conf->short_as = yystack.l_mark[0].v.number;
		}
#line 5938 "parse.c"
break;
case 73:
#line 759 "parse.y"
	{
			conf->as = yystack.l_mark[-1].v.number;
			conf->short_as = yystack.l_mark[0].v.number;
		}
#line 5946 "parse.c"
break;
case 74:
#line 763 "parse.y"
	{
			if (yystack.l_mark[0].v.addr.aid != AID_INET) {
				yyerror("router-id must be an IPv4 address");
				YYERROR;
			}
			conf->bgpid = ntohl(yystack.l_mark[0].v.addr.v4.s_addr);
		}
#line 5957 "parse.c"
break;
case 75:
#line 770 "parse.y"
	{
			if (yystack.l_mark[0].v.number < MIN_HOLDTIME || yystack.l_mark[0].v.number > USHRT_MAX) {
				yyerror("holdtime must be between %u and %u",
				    MIN_HOLDTIME, USHRT_MAX);
				YYERROR;
			}
			conf->holdtime = yystack.l_mark[0].v.number;
		}
#line 5969 "parse.c"
break;
case 76:
#line 778 "parse.y"
	{
			if (yystack.l_mark[0].v.number < MIN_HOLDTIME || yystack.l_mark[0].v.number > USHRT_MAX) {
				yyerror("holdtime must be between %u and %u",
				    MIN_HOLDTIME, USHRT_MAX);
				YYERROR;
			}
			conf->min_holdtime = yystack.l_mark[0].v.number;
		}
#line 5981 "parse.c"
break;
case 77:
#line 786 "parse.y"
	{
			if (yystack.l_mark[0].v.number < MIN_HOLDTIME || yystack.l_mark[0].v.number > USHRT_MAX) {
				yyerror("staletime must be between %u and %u",
				    MIN_HOLDTIME, USHRT_MAX);
				YYERROR;
			}
			conf->staletime = yystack.l_mark[0].v.number;
		}
#line 5993 "parse.c"
break;
case 78:
#line 794 "parse.y"
	{
			struct listen_addr	*la;
			struct sockaddr		*sa;

			if ((la = calloc(1, sizeof(struct listen_addr))) ==
			    NULL)
				fatal("parse conf_main listen on calloc");

			la->fd = -1;
			la->reconf = RECONF_REINIT;
			sa = addr2sa(&yystack.l_mark[0].v.addr, BGP_PORT, &la->sa_len);
			memcpy(&la->sa, sa, la->sa_len);
			TAILQ_INSERT_TAIL(conf->listen_addrs, la, entry);
		}
#line 6011 "parse.c"
break;
case 79:
#line 808 "parse.y"
	{
			struct listen_addr	*la;
			struct sockaddr		*sa;

			if ((la = calloc(1, sizeof(struct listen_addr))) ==
			    NULL)
				fatal("parse conf_main listen on calloc");

			la->fd = -1;
			la->reconf = RECONF_REINIT;
			sa = addr2sa(&yystack.l_mark[-2].v.addr, yystack.l_mark[0].v.number, &la->sa_len);
			memcpy(&la->sa, sa, la->sa_len);
			TAILQ_INSERT_TAIL(conf->listen_addrs, la, entry);
		}
#line 6029 "parse.c"
break;
case 80:
#line 822 "parse.y"
	{
			if (!kr_check_prio(yystack.l_mark[0].v.number)) {
				yyerror("fib-priority %lld out of range", yystack.l_mark[0].v.number);
				YYERROR;
			}
			conf->fib_priority = yystack.l_mark[0].v.number;
		}
#line 6040 "parse.c"
break;
case 81:
#line 829 "parse.y"
	{
			struct rde_rib *rr;
			rr = find_rib("Loc-RIB");
			if (rr == NULL)
				fatalx("RTABLE cannot find the main RIB!");

			if (yystack.l_mark[0].v.number == 0)
				rr->flags |= F_RIB_NOFIBSYNC;
			else
				rr->flags &= ~F_RIB_NOFIBSYNC;
		}
#line 6055 "parse.c"
break;
case 82:
#line 840 "parse.y"
	{
			if (yystack.l_mark[0].v.number == 1)
				conf->flags |= BGPD_FLAG_DECISION_TRANS_AS;
			else
				conf->flags &= ~BGPD_FLAG_DECISION_TRANS_AS;
		}
#line 6065 "parse.c"
break;
case 83:
#line 846 "parse.y"
	{
			if (yystack.l_mark[0].v.number == 1)
				conf->flags &= ~BGPD_FLAG_PERMIT_AS_SET;
			else
				conf->flags |= BGPD_FLAG_PERMIT_AS_SET;
		}
#line 6075 "parse.c"
break;
case 84:
#line 852 "parse.y"
	{
			if (!strcmp(yystack.l_mark[0].v.string, "updates"))
				conf->log |= BGPD_LOG_UPDATES;
			else {
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 6088 "parse.c"
break;
case 85:
#line 861 "parse.y"
	{
			int action;

			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT_MAX) {
				yyerror("bad timeout");
				free(yystack.l_mark[-2].v.string);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			if (!strcmp(yystack.l_mark[-2].v.string, "table"))
				action = MRT_TABLE_DUMP;
			else if (!strcmp(yystack.l_mark[-2].v.string, "table-mp"))
				action = MRT_TABLE_DUMP_MP;
			else if (!strcmp(yystack.l_mark[-2].v.string, "table-v2"))
				action = MRT_TABLE_DUMP_V2;
			else {
				yyerror("unknown mrt dump type");
				free(yystack.l_mark[-2].v.string);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-2].v.string);
			if (add_mrtconfig(action, yystack.l_mark[-1].v.string, yystack.l_mark[0].v.number, NULL, NULL) == -1) {
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-1].v.string);
		}
#line 6120 "parse.c"
break;
case 86:
#line 889 "parse.y"
	{
			int action;

			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT_MAX) {
				yyerror("bad timeout");
				free(yystack.l_mark[-3].v.string);
				free(yystack.l_mark[-2].v.string);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			if (!strcmp(yystack.l_mark[-2].v.string, "table"))
				action = MRT_TABLE_DUMP;
			else if (!strcmp(yystack.l_mark[-2].v.string, "table-mp"))
				action = MRT_TABLE_DUMP_MP;
			else if (!strcmp(yystack.l_mark[-2].v.string, "table-v2"))
				action = MRT_TABLE_DUMP_V2;
			else {
				yyerror("unknown mrt dump type");
				free(yystack.l_mark[-3].v.string);
				free(yystack.l_mark[-2].v.string);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-2].v.string);
			if (add_mrtconfig(action, yystack.l_mark[-1].v.string, yystack.l_mark[0].v.number, NULL, yystack.l_mark[-3].v.string) == -1) {
				free(yystack.l_mark[-3].v.string);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-3].v.string);
			free(yystack.l_mark[-1].v.string);
		}
#line 6156 "parse.c"
break;
case 87:
#line 921 "parse.y"
	{
			if (!strcmp(yystack.l_mark[-1].v.string, "route-age"))
				conf->flags |= BGPD_FLAG_DECISION_ROUTEAGE;
			else {
				yyerror("unknown route decision type");
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-1].v.string);
		}
#line 6170 "parse.c"
break;
case 88:
#line 931 "parse.y"
	{
			if (!strcmp(yystack.l_mark[-1].v.string, "route-age"))
				conf->flags &= ~BGPD_FLAG_DECISION_ROUTEAGE;
			else {
				yyerror("unknown route decision type");
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-1].v.string);
		}
#line 6184 "parse.c"
break;
case 89:
#line 941 "parse.y"
	{
			if (!strcmp(yystack.l_mark[0].v.string, "always"))
				conf->flags |= BGPD_FLAG_DECISION_MED_ALWAYS;
			else if (!strcmp(yystack.l_mark[0].v.string, "strict"))
				conf->flags &= ~BGPD_FLAG_DECISION_MED_ALWAYS;
			else {
				yyerror("rde med compare: "
				    "unknown setting \"%s\"", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 6201 "parse.c"
break;
case 90:
#line 954 "parse.y"
	{
			if (!strcmp(yystack.l_mark[0].v.string, "all"))
				conf->flags |= BGPD_FLAG_DECISION_ALL_PATHS;
			else if (!strcmp(yystack.l_mark[0].v.string, "default"))
				conf->flags &= ~BGPD_FLAG_DECISION_ALL_PATHS;
			else {
				yyerror("rde evaluate: "
				    "unknown setting \"%s\"", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 6218 "parse.c"
break;
case 91:
#line 967 "parse.y"
	{
			if (strcmp(yystack.l_mark[-2].v.string, "Loc-RIB") != 0) {
				yyerror("include filtered only supported in "
				    "Loc-RIB");
				YYERROR;
			}
			conf->filtered_in_locrib = 1;
		}
#line 6230 "parse.c"
break;
case 92:
#line 975 "parse.y"
	{
			if (!strcmp(yystack.l_mark[0].v.string, "bgp"))
				conf->flags |= BGPD_FLAG_NEXTHOP_BGP;
			else if (!strcmp(yystack.l_mark[0].v.string, "default"))
				conf->flags |= BGPD_FLAG_NEXTHOP_DEFAULT;
			else {
				yyerror("nexthop depend on: "
				    "unknown setting \"%s\"", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 6247 "parse.c"
break;
case 93:
#line 988 "parse.y"
	{
			struct rde_rib *rr;
			if (yystack.l_mark[0].v.number > RT_TABLEID_MAX) {
				yyerror("rtable %llu too big: max %u", yystack.l_mark[0].v.number,
				    RT_TABLEID_MAX);
				YYERROR;
			}
			if (!ktable_exists(yystack.l_mark[0].v.number, NULL)) {
				yyerror("rtable id %lld does not exist", yystack.l_mark[0].v.number);
				YYERROR;
			}
			rr = find_rib("Loc-RIB");
			if (rr == NULL)
				fatalx("RTABLE cannot find the main RIB!");
			rr->rtableid = yystack.l_mark[0].v.number;
		}
#line 6267 "parse.c"
break;
case 94:
#line 1004 "parse.y"
	{
			if (yystack.l_mark[0].v.number > USHRT_MAX || yystack.l_mark[0].v.number < 1) {
				yyerror("invalid connect-retry");
				YYERROR;
			}
			conf->connectretry = yystack.l_mark[0].v.number;
		}
#line 6278 "parse.c"
break;
case 95:
#line 1011 "parse.y"
	{
			if (strlen(yystack.l_mark[-1].v.string) >=
			    sizeof(((struct sockaddr_un *)0)->sun_path)) {
				yyerror("socket path too long");
				YYERROR;
			}
			if (yystack.l_mark[0].v.number) {
				free(conf->rcsock);
				conf->rcsock = yystack.l_mark[-1].v.string;
			} else {
				free(conf->csock);
				conf->csock = yystack.l_mark[-1].v.string;
			}
		}
#line 6296 "parse.c"
break;
case 96:
#line 1027 "parse.y"
	{
			if ((currib = add_rib(yystack.l_mark[0].v.string)) == NULL) {
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 6307 "parse.c"
break;
case 97:
#line 1033 "parse.y"
	{
			currib = NULL;
		}
#line 6314 "parse.c"
break;
case 99:
#line 1038 "parse.y"
	{
			if (yystack.l_mark[-1].v.number > RT_TABLEID_MAX) {
				yyerror("rtable %llu too big: max %u", yystack.l_mark[-1].v.number,
				    RT_TABLEID_MAX);
				YYERROR;
			}
			if (rib_add_fib(currib, yystack.l_mark[-1].v.number) == -1)
				YYERROR;
		}
#line 6327 "parse.c"
break;
case 100:
#line 1047 "parse.y"
	{
			if (yystack.l_mark[-1].v.number) {
				yyerror("bad rde rib definition");
				YYERROR;
			}
			currib->flags |= F_RIB_NOEVALUATE;
		}
#line 6338 "parse.c"
break;
case 102:
#line 1057 "parse.y"
	{
			if (yystack.l_mark[0].v.number == 0)
				currib->flags |= F_RIB_NOFIBSYNC;
			else
				currib->flags &= ~F_RIB_NOFIBSYNC;
		}
#line 6348 "parse.c"
break;
case 103:
#line 1065 "parse.y"
	{
			int action;

			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT_MAX) {
				yyerror("bad timeout");
				free(yystack.l_mark[-3].v.string);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			if (!strcmp(yystack.l_mark[-3].v.string, "all"))
				action = yystack.l_mark[-2].v.number ? MRT_ALL_IN : MRT_ALL_OUT;
			else if (!strcmp(yystack.l_mark[-3].v.string, "updates"))
				action = yystack.l_mark[-2].v.number ? MRT_UPDATE_IN : MRT_UPDATE_OUT;
			else {
				yyerror("unknown mrt msg dump type");
				free(yystack.l_mark[-3].v.string);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			if (add_mrtconfig(action, yystack.l_mark[-1].v.string, yystack.l_mark[0].v.number, curpeer, NULL) ==
			    -1) {
				free(yystack.l_mark[-3].v.string);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-3].v.string);
			free(yystack.l_mark[-1].v.string);
		}
#line 6380 "parse.c"
break;
case 104:
#line 1095 "parse.y"
	{
			struct network	*n, *m;

			if ((n = calloc(1, sizeof(struct network))) == NULL)
				fatal("new_network");
			memcpy(&n->net.prefix, &yystack.l_mark[-1].v.prefix.prefix,
			    sizeof(n->net.prefix));
			n->net.prefixlen = yystack.l_mark[-1].v.prefix.len;
			filterset_move(yystack.l_mark[0].v.filter_set_head, &n->net.attrset);
			free(yystack.l_mark[0].v.filter_set_head);
			TAILQ_FOREACH(m, netconf, entry) {
				if (n->net.type == m->net.type &&
				    n->net.prefixlen == m->net.prefixlen &&
				    prefix_compare(&n->net.prefix,
				    &m->net.prefix, n->net.prefixlen) == 0)
					yyerror("duplicate prefix "
					    "in network statement");
			}

			TAILQ_INSERT_TAIL(netconf, n, entry);
		}
#line 6405 "parse.c"
break;
case 105:
#line 1116 "parse.y"
	{
			struct prefixset *ps;
			struct network	*n;
			if ((ps = find_prefixset(yystack.l_mark[-1].v.string, &conf->prefixsets))
			    == NULL) {
				yyerror("prefix-set '%s' not defined", yystack.l_mark[-1].v.string);
				free(yystack.l_mark[-1].v.string);
				filterset_free(yystack.l_mark[0].v.filter_set_head);
				free(yystack.l_mark[0].v.filter_set_head);
				YYERROR;
			}
			if (ps->sflags & PREFIXSET_FLAG_OPS) {
				yyerror("prefix-set %s has prefixlen operators "
				    "and cannot be used in network statements.",
				    ps->name);
				free(yystack.l_mark[-1].v.string);
				filterset_free(yystack.l_mark[0].v.filter_set_head);
				free(yystack.l_mark[0].v.filter_set_head);
				YYERROR;
			}
			if ((n = calloc(1, sizeof(struct network))) == NULL)
				fatal("new_network");
			strlcpy(n->net.psname, ps->name, sizeof(n->net.psname));
			filterset_move(yystack.l_mark[0].v.filter_set_head, &n->net.attrset);
			n->net.type = NETWORK_PREFIXSET;
			TAILQ_INSERT_TAIL(netconf, n, entry);
			free(yystack.l_mark[-1].v.string);
			free(yystack.l_mark[0].v.filter_set_head);
		}
#line 6438 "parse.c"
break;
case 106:
#line 1145 "parse.y"
	{
			struct network	*n;

			if ((n = calloc(1, sizeof(struct network))) == NULL)
				fatal("new_network");
			if (afi2aid(yystack.l_mark[-3].v.number, SAFI_UNICAST, &n->net.prefix.aid) ==
			    -1) {
				yyerror("unknown address family");
				filterset_free(yystack.l_mark[0].v.filter_set_head);
				free(yystack.l_mark[0].v.filter_set_head);
				YYERROR;
			}
			n->net.type = NETWORK_RTLABEL;
			n->net.rtlabel = rtlabel_name2id(yystack.l_mark[-1].v.string);
			filterset_move(yystack.l_mark[0].v.filter_set_head, &n->net.attrset);
			free(yystack.l_mark[0].v.filter_set_head);

			TAILQ_INSERT_TAIL(netconf, n, entry);
		}
#line 6461 "parse.c"
break;
case 107:
#line 1164 "parse.y"
	{
			struct network	*n;
			if (!kr_check_prio(yystack.l_mark[-1].v.number)) {
				yyerror("priority %lld out of range", yystack.l_mark[-1].v.number);
				YYERROR;
			}

			if ((n = calloc(1, sizeof(struct network))) == NULL)
				fatal("new_network");
			if (afi2aid(yystack.l_mark[-3].v.number, SAFI_UNICAST, &n->net.prefix.aid) ==
			    -1) {
				yyerror("unknown address family");
				filterset_free(yystack.l_mark[0].v.filter_set_head);
				free(yystack.l_mark[0].v.filter_set_head);
				YYERROR;
			}
			n->net.type = NETWORK_PRIORITY;
			n->net.priority = yystack.l_mark[-1].v.number;
			filterset_move(yystack.l_mark[0].v.filter_set_head, &n->net.attrset);
			free(yystack.l_mark[0].v.filter_set_head);

			TAILQ_INSERT_TAIL(netconf, n, entry);
		}
#line 6488 "parse.c"
break;
case 108:
#line 1187 "parse.y"
	{
			struct network	*n;

			if ((n = calloc(1, sizeof(struct network))) == NULL)
				fatal("new_network");
			if (afi2aid(yystack.l_mark[-2].v.number, SAFI_UNICAST, &n->net.prefix.aid) ==
			    -1) {
				yyerror("unknown address family");
				filterset_free(yystack.l_mark[0].v.filter_set_head);
				free(yystack.l_mark[0].v.filter_set_head);
				YYERROR;
			}
			n->net.type = yystack.l_mark[-1].v.number ? NETWORK_STATIC : NETWORK_CONNECTED;
			filterset_move(yystack.l_mark[0].v.filter_set_head, &n->net.attrset);
			free(yystack.l_mark[0].v.filter_set_head);

			TAILQ_INSERT_TAIL(netconf, n, entry);
		}
#line 6510 "parse.c"
break;
case 109:
#line 1207 "parse.y"
	{
			if ((curflow = calloc(1, sizeof(*curflow))) == NULL)
				fatal("new_flowspec");
			curflow->aid = yystack.l_mark[0].v.number;
		}
#line 6519 "parse.c"
break;
case 110:
#line 1211 "parse.y"
	{
			struct flowspec_config *f;

			f = flow_to_flowspec(curflow);
			if (f == NULL) {
				yyerror("out of memory");
				free(yystack.l_mark[0].v.filter_set_head);
				flow_free(curflow);
				curflow = NULL;
				YYERROR;
			}
			filterset_move(yystack.l_mark[0].v.filter_set_head, &f->attrset);
			free(yystack.l_mark[0].v.filter_set_head);
			flow_free(curflow);
			curflow = NULL;

			if (RB_INSERT(flowspec_tree, &conf->flowspecs, f) !=
			    NULL) {
				yyerror("duplicate flowspec definition");
				flowspec_free(f);
				YYERROR;
			}
		}
#line 6546 "parse.c"
break;
case 113:
#line 1240 "parse.y"
	{
			curflow->type = FLOWSPEC_TYPE_PROTO;
			if (push_unary_numop(OP_EQ, yystack.l_mark[0].v.number) == -1)
				YYERROR;
		}
#line 6555 "parse.c"
break;
case 114:
#line 1245 "parse.y"
	{
			curflow->type = FLOWSPEC_TYPE_PROTO;
			if (push_unary_numop(OP_EQ, yystack.l_mark[0].v.number) == -1)
				YYERROR;
		}
#line 6564 "parse.c"
break;
case 115:
#line 1252 "parse.y"
	{
			struct protoent *p;

			p = getprotobyname(yystack.l_mark[0].v.string);
			if (p == NULL) {
				yyerror("unknown protocol %s", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			yyval.v.number = p->p_proto;
			free(yystack.l_mark[0].v.string);
		}
#line 6580 "parse.c"
break;
case 116:
#line 1264 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > 255) {
				yyerror("protocol outside range");
				YYERROR;
			}
			yyval.v.number = yystack.l_mark[0].v.number;
		}
#line 6591 "parse.c"
break;
case 117:
#line 1273 "parse.y"
	{
			curflow->type = FLOWSPEC_TYPE_SRC_PORT;
			curflow->addr_type = FLOWSPEC_TYPE_SOURCE;
		}
#line 6599 "parse.c"
break;
case 119:
#line 1279 "parse.y"
	{
			curflow->type = FLOWSPEC_TYPE_DST_PORT;
			curflow->addr_type = FLOWSPEC_TYPE_DEST;
		}
#line 6607 "parse.c"
break;
case 125:
#line 1291 "parse.y"
	{
			if (push_prefix(&yystack.l_mark[0].v.prefix.prefix, yystack.l_mark[0].v.prefix.len) == -1)
				YYERROR;
		}
#line 6615 "parse.c"
break;
case 130:
#line 1305 "parse.y"
	{
			if (push_unary_numop(OP_EQ, yystack.l_mark[0].v.number) == -1)
				YYERROR;
		}
#line 6623 "parse.c"
break;
case 131:
#line 1309 "parse.y"
	{
			if (push_unary_numop(yystack.l_mark[-1].v.u8, yystack.l_mark[0].v.number) == -1)
				YYERROR;
		}
#line 6631 "parse.c"
break;
case 132:
#line 1313 "parse.y"
	{
			if (push_binary_numop(yystack.l_mark[-1].v.u8, yystack.l_mark[-2].v.number, yystack.l_mark[0].v.number))
				YYERROR;
		}
#line 6639 "parse.c"
break;
case 133:
#line 1319 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 1 || yystack.l_mark[0].v.number > USHRT_MAX) {
				yyerror("port must be between %u and %u",
				    1, USHRT_MAX);
				YYERROR;
			}
			yyval.v.number = yystack.l_mark[0].v.number;
		}
#line 6651 "parse.c"
break;
case 134:
#line 1327 "parse.y"
	{
			if ((yyval.v.number = getservice(yystack.l_mark[0].v.string)) == -1) {
				yyerror("unknown port '%s'", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 6663 "parse.c"
break;
case 141:
#line 1347 "parse.y"
	{
			curflow->type = FLOWSPEC_TYPE_TCP_FLAGS;
		}
#line 6670 "parse.c"
break;
case 143:
#line 1350 "parse.y"
	{
			curflow->type = FLOWSPEC_TYPE_FRAG;
		}
#line 6677 "parse.c"
break;
case 146:
#line 1354 "parse.y"
	{
			curflow->type = FLOWSPEC_TYPE_PKT_LEN;
		}
#line 6684 "parse.c"
break;
case 148:
#line 1358 "parse.y"
	{
			curflow->type = FLOWSPEC_TYPE_DSCP;
			if (push_unary_numop(OP_EQ, yystack.l_mark[0].v.number >> 2) == -1)
				YYERROR;
		}
#line 6693 "parse.c"
break;
case 149:
#line 1365 "parse.y"
	{
			if ((yystack.l_mark[-2].v.number & yystack.l_mark[0].v.number) != yystack.l_mark[-2].v.number) {
				yyerror("bad flag combination, "
				    "check bit not in mask");
				YYERROR;
			}
			if (push_binop(FLOWSPEC_OP_BIT_MATCH, yystack.l_mark[-2].v.number) == -1)
				YYERROR;
			/* check if extra mask op is needed */
			if (yystack.l_mark[0].v.number & ~yystack.l_mark[-2].v.number) {
				if (push_binop(FLOWSPEC_OP_BIT_NOT |
				    FLOWSPEC_OP_AND, yystack.l_mark[0].v.number & ~yystack.l_mark[-2].v.number) == -1)
					YYERROR;
			}
		}
#line 6712 "parse.c"
break;
case 150:
#line 1380 "parse.y"
	{
			if (push_binop(FLOWSPEC_OP_BIT_NOT, yystack.l_mark[0].v.number) == -1)
				YYERROR;
		}
#line 6720 "parse.c"
break;
case 151:
#line 1384 "parse.y"
	{
			if (push_binop(0, yystack.l_mark[0].v.number) == -1)
				YYERROR;
		}
#line 6728 "parse.c"
break;
case 153:
#line 1391 "parse.y"
	{
			if ((yyval.v.number = parse_flags(yystack.l_mark[0].v.string)) < 0) {
				yyerror("bad flags %s", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 6740 "parse.c"
break;
case 158:
#line 1409 "parse.y"
	{
			curflow->type = FLOWSPEC_TYPE_ICMP_TYPE;
			if (push_unary_numop(OP_EQ, yystack.l_mark[0].v.number) == -1)
				YYERROR;
		}
#line 6749 "parse.c"
break;
case 159:
#line 1414 "parse.y"
	{
			int code;

			if ((code = geticmpcodebyname(yystack.l_mark[-2].v.number, yystack.l_mark[0].v.string, curflow->aid)) ==
			    -1) {
				yyerror("unknown icmp-code %s", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);

			curflow->type = FLOWSPEC_TYPE_ICMP_TYPE;
			if (push_unary_numop(OP_EQ, yystack.l_mark[-2].v.number) == -1)
				YYERROR;
			curflow->type = FLOWSPEC_TYPE_ICMP_CODE;
			if (push_unary_numop(OP_EQ, code) == -1)
				YYERROR;
		}
#line 6771 "parse.c"
break;
case 160:
#line 1432 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > 255) {
				yyerror("illegal icmp-code %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			curflow->type = FLOWSPEC_TYPE_ICMP_TYPE;
			if (push_unary_numop(OP_EQ, yystack.l_mark[-2].v.number) == -1)
				YYERROR;
			curflow->type = FLOWSPEC_TYPE_ICMP_CODE;
			if (push_unary_numop(OP_EQ, yystack.l_mark[0].v.number) == -1)
				YYERROR;
		}
#line 6787 "parse.c"
break;
case 161:
#line 1446 "parse.y"
	{
			int type;

			if ((type = geticmptypebyname(yystack.l_mark[0].v.string, curflow->aid)) ==
			    -1) {
				yyerror("unknown icmp-type %s", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			yyval.v.number = type;
			free(yystack.l_mark[0].v.string);
		}
#line 6803 "parse.c"
break;
case 162:
#line 1458 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > 255) {
				yyerror("illegal icmp-type %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			yyval.v.number = yystack.l_mark[0].v.number;
		}
#line 6814 "parse.c"
break;
case 163:
#line 1467 "parse.y"
	{
			int val;
			char *end;

			if (map_tos(yystack.l_mark[0].v.string, &val))
				yyval.v.number = val;
			else if (yystack.l_mark[0].v.string[0] == '0' && yystack.l_mark[0].v.string[1] == 'x') {
				errno = 0;
				yyval.v.number = strtoul(yystack.l_mark[0].v.string, &end, 16);
				if (errno || *end != '\0')
					yyval.v.number = 256;
			} else
				yyval.v.number = 256;
			if (yyval.v.number < 0 || yyval.v.number > 255) {
				yyerror("illegal tos value %s", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 6838 "parse.c"
break;
case 164:
#line 1487 "parse.y"
	{
			if (yyval.v.number < 0 || yyval.v.number > 255) {
				yyerror("illegal tos value %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			yyval.v.number = yystack.l_mark[0].v.number;
		}
#line 6849 "parse.c"
break;
case 169:
#line 1504 "parse.y"
	{
			if (push_unary_numop(OP_EQ, yystack.l_mark[0].v.number) == -1)
				YYERROR;
		}
#line 6857 "parse.c"
break;
case 170:
#line 1508 "parse.y"
	{
			if (push_unary_numop(yystack.l_mark[-1].v.u8, yystack.l_mark[0].v.number) == -1)
				YYERROR;
		}
#line 6865 "parse.c"
break;
case 171:
#line 1512 "parse.y"
	{
			if (push_binary_numop(yystack.l_mark[-1].v.u8, yystack.l_mark[-2].v.number, yystack.l_mark[0].v.number) == -1)
				YYERROR;
		}
#line 6873 "parse.c"
break;
case 172:
#line 1518 "parse.y"
	{
			if (yyval.v.number < 0 || yyval.v.number > USHRT_MAX) {
				yyerror("illegal ptk length value %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			yyval.v.number = yystack.l_mark[0].v.number;
		}
#line 6884 "parse.c"
break;
case 173:
#line 1526 "parse.y"
	{ yyval.v.number = 1; }
#line 6889 "parse.c"
break;
case 174:
#line 1527 "parse.y"
	{ yyval.v.number = 0; }
#line 6894 "parse.c"
break;
case 175:
#line 1530 "parse.y"
	{ yyval.v.number = 0; }
#line 6899 "parse.c"
break;
case 176:
#line 1531 "parse.y"
	{ yyval.v.number = 1; }
#line 6904 "parse.c"
break;
case 177:
#line 1534 "parse.y"
	{
			uint8_t	len;

			if (!host(yystack.l_mark[0].v.string, &yyval.v.addr, &len)) {
				yyerror("could not parse address spec \"%s\"",
				    yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);

			if ((yyval.v.addr.aid == AID_INET && len != 32) ||
			    (yyval.v.addr.aid == AID_INET6 && len != 128)) {
				/* unreachable */
				yyerror("got prefixlen %u, expected %u",
				    len, yyval.v.addr.aid == AID_INET ? 32 : 128);
				YYERROR;
			}
		}
#line 6927 "parse.c"
break;
case 178:
#line 1555 "parse.y"
	{
			char	*s;
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > 128) {
				yyerror("bad prefixlen %lld", yystack.l_mark[0].v.number);
				free(yystack.l_mark[-2].v.string);
				YYERROR;
			}
			if (asprintf(&s, "%s/%lld", yystack.l_mark[-2].v.string, yystack.l_mark[0].v.number) == -1)
				fatal(NULL);
			free(yystack.l_mark[-2].v.string);

			if (!host(s, &yyval.v.prefix.prefix, &yyval.v.prefix.len)) {
				yyerror("could not parse address \"%s\"", s);
				free(s);
				YYERROR;
			}
			free(s);
		}
#line 6949 "parse.c"
break;
case 179:
#line 1573 "parse.y"
	{
			char	*s;

			/* does not match IPv6 */
			if (yystack.l_mark[-2].v.number < 0 || yystack.l_mark[-2].v.number > 255 || yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > 32) {
				yyerror("bad prefix %lld/%lld", yystack.l_mark[-2].v.number, yystack.l_mark[0].v.number);
				YYERROR;
			}
			if (asprintf(&s, "%lld/%lld", yystack.l_mark[-2].v.number, yystack.l_mark[0].v.number) == -1)
				fatal(NULL);

			if (!host(s, &yyval.v.prefix.prefix, &yyval.v.prefix.len)) {
				yyerror("could not parse address \"%s\"", s);
				free(s);
				YYERROR;
			}
			free(s);
		}
#line 6971 "parse.c"
break;
case 180:
#line 1593 "parse.y"
	{
			memcpy(&yyval.v.prefix.prefix, &yystack.l_mark[0].v.addr, sizeof(struct bgpd_addr));
			if (yyval.v.prefix.prefix.aid == AID_INET)
				yyval.v.prefix.len = 32;
			else
				yyval.v.prefix.len = 128;
		}
#line 6982 "parse.c"
break;
case 182:
#line 1603 "parse.y"
	{ yyval.v.number = 0; }
#line 6987 "parse.c"
break;
case 184:
#line 1607 "parse.y"
	{
			u_int rdomain, label;

			if (get_mpe_config(yystack.l_mark[0].v.string, &rdomain, &label) == -1) {
				if ((cmd_opts & BGPD_OPT_NOACTION) == 0) {
					yyerror("troubles getting config of %s",
					    yystack.l_mark[0].v.string);
					free(yystack.l_mark[0].v.string);
					free(yystack.l_mark[-2].v.string);
					YYERROR;
				}
			}

			if (!(curvpn = calloc(1, sizeof(struct l3vpn))))
				fatal(NULL);
			strlcpy(curvpn->ifmpe, yystack.l_mark[0].v.string, IFNAMSIZ);

			if (strlcpy(curvpn->descr, yystack.l_mark[-2].v.string,
			    sizeof(curvpn->descr)) >=
			    sizeof(curvpn->descr)) {
				yyerror("descr \"%s\" too long: max %zu",
				    yystack.l_mark[-2].v.string, sizeof(curvpn->descr) - 1);
				free(yystack.l_mark[-2].v.string);
				free(yystack.l_mark[0].v.string);
				free(curvpn);
				curvpn = NULL;
				YYERROR;
			}
			free(yystack.l_mark[-2].v.string);
			free(yystack.l_mark[0].v.string);

			TAILQ_INIT(&curvpn->import);
			TAILQ_INIT(&curvpn->export);
			TAILQ_INIT(&curvpn->net_l);
			curvpn->label = label;
			curvpn->rtableid = rdomain;
			netconf = &curvpn->net_l;
		}
#line 7029 "parse.c"
break;
case 185:
#line 1644 "parse.y"
	{
			/* insert into list */
			SIMPLEQ_INSERT_TAIL(&conf->l3vpns, curvpn, entry);
			curvpn = NULL;
			netconf = &conf->networks;
		}
#line 7039 "parse.c"
break;
case 190:
#line 1658 "parse.y"
	{
			struct community	ext;

			memset(&ext, 0, sizeof(ext));
			if (parseextcommunity(&ext, "rt", yystack.l_mark[0].v.string) == -1) {
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
			/*
			 * RD is almost encoded like an ext-community,
			 * but only almost so convert here.
			 */
			if (community_to_rd(&ext, &curvpn->rd) == -1) {
				yyerror("bad encoding of rd");
				YYERROR;
			}
		}
#line 7061 "parse.c"
break;
case 191:
#line 1676 "parse.y"
	{
			struct filter_set	*set;

			if ((set = calloc(1, sizeof(struct filter_set))) ==
			    NULL)
				fatal(NULL);
			set->type = ACTION_SET_COMMUNITY;
			if (parseextcommunity(&set->action.community,
			    yystack.l_mark[-1].v.string, yystack.l_mark[0].v.string) == -1) {
				free(yystack.l_mark[0].v.string);
				free(yystack.l_mark[-1].v.string);
				free(set);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
			free(yystack.l_mark[-1].v.string);
			TAILQ_INSERT_TAIL(&curvpn->export, set, entry);
		}
#line 7083 "parse.c"
break;
case 192:
#line 1694 "parse.y"
	{
			struct filter_set	*set;

			if ((set = calloc(1, sizeof(struct filter_set))) ==
			    NULL)
				fatal(NULL);
			set->type = ACTION_SET_COMMUNITY;
			if (parseextcommunity(&set->action.community,
			    yystack.l_mark[-1].v.string, yystack.l_mark[0].v.string) == -1) {
				free(yystack.l_mark[0].v.string);
				free(yystack.l_mark[-1].v.string);
				free(set);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
			free(yystack.l_mark[-1].v.string);
			TAILQ_INSERT_TAIL(&curvpn->import, set, entry);
		}
#line 7105 "parse.c"
break;
case 193:
#line 1712 "parse.y"
	{
			if (yystack.l_mark[0].v.number == 0)
				curvpn->flags |= F_RIB_NOFIBSYNC;
			else
				curvpn->flags &= ~F_RIB_NOFIBSYNC;
		}
#line 7115 "parse.c"
break;
case 195:
#line 1721 "parse.y"
	{ curpeer = new_peer(); }
#line 7120 "parse.c"
break;
case 196:
#line 1722 "parse.y"
	{
			memcpy(&curpeer->conf.remote_addr, &yystack.l_mark[0].v.prefix.prefix,
			    sizeof(curpeer->conf.remote_addr));
			curpeer->conf.remote_masklen = yystack.l_mark[0].v.prefix.len;
			if ((yystack.l_mark[0].v.prefix.prefix.aid == AID_INET && yystack.l_mark[0].v.prefix.len != 32) ||
			    (yystack.l_mark[0].v.prefix.prefix.aid == AID_INET6 && yystack.l_mark[0].v.prefix.len != 128))
				curpeer->conf.template = 1;
			if (get_id(curpeer)) {
				yyerror("get_id failed");
				YYERROR;
			}
		}
#line 7136 "parse.c"
break;
case 197:
#line 1734 "parse.y"
	{
			uint8_t		aid;

			if (curpeer_filter[0] != NULL)
				TAILQ_INSERT_TAIL(peerfilter_l,
				    curpeer_filter[0], entry);
			if (curpeer_filter[1] != NULL)
				TAILQ_INSERT_TAIL(peerfilter_l,
				    curpeer_filter[1], entry);
			curpeer_filter[0] = NULL;
			curpeer_filter[1] = NULL;

			/*
			 * Check if any MP capa is set, if none is set and
			 * and the default AID was not disabled via none then
			 * enable it. Finally fixup the disabled AID.
			 */
			for (aid = AID_MIN; aid < AID_MAX; aid++) {
				if (curpeer->conf.capabilities.mp[aid] > 0)
					break;
			}
			if (aid == AID_MAX &&
			    curpeer->conf.capabilities.mp[
			    curpeer->conf.remote_addr.aid] != -1)
				curpeer->conf.capabilities.mp[
				    curpeer->conf.remote_addr.aid] = 1;
			for (aid = AID_MIN; aid < AID_MAX; aid++) {
				if (curpeer->conf.capabilities.mp[aid] == -1)
					curpeer->conf.capabilities.mp[aid] = 0;
			}

			if (neighbor_consistent(curpeer) == -1) {
				free(curpeer);
				YYERROR;
			}
			if (RB_INSERT(peer_head, new_peers, curpeer) != NULL)
				fatalx("%s: peer tree is corrupt", __func__);
			curpeer = curgroup;
		}
#line 7179 "parse.c"
break;
case 198:
#line 1775 "parse.y"
	{
			curgroup = curpeer = new_group();
			if (strlcpy(curgroup->conf.group, yystack.l_mark[0].v.string,
			    sizeof(curgroup->conf.group)) >=
			    sizeof(curgroup->conf.group)) {
				yyerror("group name \"%s\" too long: max %zu",
				    yystack.l_mark[0].v.string, sizeof(curgroup->conf.group) - 1);
				free(yystack.l_mark[0].v.string);
				free(curgroup);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
			if (get_id(curgroup)) {
				yyerror("get_id failed");
				free(curgroup);
				YYERROR;
			}
		}
#line 7201 "parse.c"
break;
case 199:
#line 1792 "parse.y"
	{
			if (curgroup_filter[0] != NULL)
				TAILQ_INSERT_TAIL(groupfilter_l,
				    curgroup_filter[0], entry);
			if (curgroup_filter[1] != NULL)
				TAILQ_INSERT_TAIL(groupfilter_l,
				    curgroup_filter[1], entry);
			curgroup_filter[0] = NULL;
			curgroup_filter[1] = NULL;

			free(curgroup);
			curgroup = NULL;
		}
#line 7218 "parse.c"
break;
case 205:
#line 1814 "parse.y"
	{ yyval.v.number = 0; }
#line 7223 "parse.c"
break;
case 206:
#line 1815 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 1 || yystack.l_mark[0].v.number > USHRT_MAX) {
				yyerror("additional paths must be between "
				    "%u and %u", 1, USHRT_MAX);
				YYERROR;
			}
			yyval.v.number = yystack.l_mark[0].v.number;
		}
#line 7235 "parse.c"
break;
case 207:
#line 1825 "parse.y"
	{ yyval.v.number = 0; }
#line 7240 "parse.c"
break;
case 208:
#line 1826 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 1 || yystack.l_mark[0].v.number > USHRT_MAX) {
				yyerror("maximum additional paths must be "
				    "between %u and %u", 1, USHRT_MAX);
				YYERROR;
			}
			yyval.v.number = yystack.l_mark[0].v.number;
		}
#line 7252 "parse.c"
break;
case 216:
#line 1847 "parse.y"
	{
			curpeer->conf.remote_as = yystack.l_mark[0].v.number;
		}
#line 7259 "parse.c"
break;
case 217:
#line 1850 "parse.y"
	{
			curpeer->conf.local_as = yystack.l_mark[0].v.number;
			if (yystack.l_mark[0].v.number > USHRT_MAX)
				curpeer->conf.local_short_as = AS_TRANS;
			else
				curpeer->conf.local_short_as = yystack.l_mark[0].v.number;
		}
#line 7270 "parse.c"
break;
case 218:
#line 1857 "parse.y"
	{
			curpeer->conf.local_as = yystack.l_mark[-1].v.number;
			curpeer->conf.local_short_as = yystack.l_mark[0].v.number;
		}
#line 7278 "parse.c"
break;
case 219:
#line 1861 "parse.y"
	{
			if (strlcpy(curpeer->conf.descr, yystack.l_mark[0].v.string,
			    sizeof(curpeer->conf.descr)) >=
			    sizeof(curpeer->conf.descr)) {
				yyerror("descr \"%s\" too long: max %zu",
				    yystack.l_mark[0].v.string, sizeof(curpeer->conf.descr) - 1);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 7293 "parse.c"
break;
case 220:
#line 1872 "parse.y"
	{
			if (yystack.l_mark[0].v.addr.aid == AID_INET)
				memcpy(&curpeer->conf.local_addr_v4, &yystack.l_mark[0].v.addr,
				    sizeof(curpeer->conf.local_addr_v4));
			else if (yystack.l_mark[0].v.addr.aid == AID_INET6)
				memcpy(&curpeer->conf.local_addr_v6, &yystack.l_mark[0].v.addr,
				    sizeof(curpeer->conf.local_addr_v6));
			else {
				yyerror("Unsupported address family %s for "
				    "local-addr", aid2str(yystack.l_mark[0].v.addr.aid));
				YYERROR;
			}
		}
#line 7310 "parse.c"
break;
case 221:
#line 1885 "parse.y"
	{
			if (yystack.l_mark[-1].v.number) {
				yyerror("bad local-address definition");
				YYERROR;
			}
			memset(&curpeer->conf.local_addr_v4, 0,
			    sizeof(curpeer->conf.local_addr_v4));
			memset(&curpeer->conf.local_addr_v6, 0,
			    sizeof(curpeer->conf.local_addr_v6));
		}
#line 7324 "parse.c"
break;
case 222:
#line 1895 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 2 || yystack.l_mark[0].v.number > 255) {
				yyerror("invalid multihop distance %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			curpeer->conf.distance = yystack.l_mark[0].v.number;
		}
#line 7335 "parse.c"
break;
case 223:
#line 1902 "parse.y"
	{
			curpeer->conf.passive = 1;
		}
#line 7342 "parse.c"
break;
case 224:
#line 1905 "parse.y"
	{
			curpeer->conf.down = 1;
		}
#line 7349 "parse.c"
break;
case 225:
#line 1908 "parse.y"
	{
			curpeer->conf.down = 1;
			if (strlcpy(curpeer->conf.reason, yystack.l_mark[0].v.string,
				sizeof(curpeer->conf.reason)) >=
				sizeof(curpeer->conf.reason)) {
				    yyerror("shutdown reason too long");
				    free(yystack.l_mark[0].v.string);
				    YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 7364 "parse.c"
break;
case 226:
#line 1919 "parse.y"
	{
			if (!find_rib(yystack.l_mark[0].v.string)) {
				yyerror("rib \"%s\" does not exist.", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			if (strlcpy(curpeer->conf.rib, yystack.l_mark[0].v.string,
			    sizeof(curpeer->conf.rib)) >=
			    sizeof(curpeer->conf.rib)) {
				yyerror("rib name \"%s\" too long: max %zu",
				    yystack.l_mark[0].v.string, sizeof(curpeer->conf.rib) - 1);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 7384 "parse.c"
break;
case 227:
#line 1935 "parse.y"
	{
			if (yystack.l_mark[0].v.number < MIN_HOLDTIME || yystack.l_mark[0].v.number > USHRT_MAX) {
				yyerror("holdtime must be between %u and %u",
				    MIN_HOLDTIME, USHRT_MAX);
				YYERROR;
			}
			curpeer->conf.holdtime = yystack.l_mark[0].v.number;
		}
#line 7396 "parse.c"
break;
case 228:
#line 1943 "parse.y"
	{
			if (yystack.l_mark[0].v.number < MIN_HOLDTIME || yystack.l_mark[0].v.number > USHRT_MAX) {
				yyerror("holdtime must be between %u and %u",
				    MIN_HOLDTIME, USHRT_MAX);
				YYERROR;
			}
			curpeer->conf.min_holdtime = yystack.l_mark[0].v.number;
		}
#line 7408 "parse.c"
break;
case 229:
#line 1951 "parse.y"
	{
			if (yystack.l_mark[0].v.number < MIN_HOLDTIME || yystack.l_mark[0].v.number > USHRT_MAX) {
				yyerror("staletime must be between %u and %u",
				    MIN_HOLDTIME, USHRT_MAX);
				YYERROR;
			}
			curpeer->conf.staletime = yystack.l_mark[0].v.number;
		}
#line 7420 "parse.c"
break;
case 230:
#line 1959 "parse.y"
	{
			uint8_t		aid, safi;
			uint16_t	afi;

			if (yystack.l_mark[-1].v.number == SAFI_NONE) {
				for (aid = AID_MIN; aid < AID_MAX; aid++) {
					if (aid2afi(aid, &afi, &safi) == -1 ||
					    afi != yystack.l_mark[-2].v.number)
						continue;
					curpeer->conf.capabilities.mp[aid] = -1;
				}
			} else {
				if (afi2aid(yystack.l_mark[-2].v.number, yystack.l_mark[-1].v.number, &aid) == -1) {
					yyerror("unknown AFI/SAFI pair");
					YYERROR;
				}
				if (yystack.l_mark[0].v.number)
					curpeer->conf.capabilities.mp[aid] = 2;
				else
					curpeer->conf.capabilities.mp[aid] = 1;
			}
		}
#line 7446 "parse.c"
break;
case 231:
#line 1981 "parse.y"
	{
			if (yystack.l_mark[0].v.number)
				curpeer->conf.capabilities.mp[AID_EVPN] = 2;
			else
				curpeer->conf.capabilities.mp[AID_EVPN] = 1;
		}
#line 7456 "parse.c"
break;
case 232:
#line 1987 "parse.y"
	{
			curpeer->conf.capabilities.refresh = yystack.l_mark[0].v.number;
		}
#line 7463 "parse.c"
break;
case 233:
#line 1990 "parse.y"
	{
			curpeer->conf.capabilities.enhanced_rr = yystack.l_mark[0].v.number;
		}
#line 7470 "parse.c"
break;
case 234:
#line 1993 "parse.y"
	{
			curpeer->conf.capabilities.grestart.restart = yystack.l_mark[0].v.number;
		}
#line 7477 "parse.c"
break;
case 235:
#line 1996 "parse.y"
	{
			curpeer->conf.capabilities.grestart.grnotification = yystack.l_mark[0].v.number;
		}
#line 7484 "parse.c"
break;
case 236:
#line 1999 "parse.y"
	{
			curpeer->conf.capabilities.as4byte = yystack.l_mark[0].v.number;
		}
#line 7491 "parse.c"
break;
case 237:
#line 2002 "parse.y"
	{
			int8_t *ap = curpeer->conf.capabilities.add_path;
			uint8_t i;

			for (i = AID_MIN; i < AID_MAX; i++) {
				if (yystack.l_mark[0].v.number) {
					if (yystack.l_mark[0].v.number == 2)
						ap[i] |= CAPA_AP_RECV_ENFORCE;
					ap[i] |= CAPA_AP_RECV;
				} else
					ap[i] &= ~CAPA_AP_RECV;
			}
		}
#line 7508 "parse.c"
break;
case 238:
#line 2015 "parse.y"
	{
			int8_t *ap = curpeer->conf.capabilities.add_path;
			enum addpath_mode mode;
			u_int8_t i;

			if (!strcmp(yystack.l_mark[-3].v.string, "no")) {
				free(yystack.l_mark[-3].v.string);
				if (yystack.l_mark[-2].v.number != 0 || yystack.l_mark[-1].v.number != 0 || yystack.l_mark[0].v.number != 0) {
					yyerror("no additional option allowed "
					    "for 'add-path send no'");
					YYERROR;
				}
				mode = ADDPATH_EVAL_NONE;
			} else if (!strcmp(yystack.l_mark[-3].v.string, "all")) {
				free(yystack.l_mark[-3].v.string);
				if (yystack.l_mark[-2].v.number != 0 || yystack.l_mark[-1].v.number != 0) {
					yyerror("no additional option allowed "
					    "for 'add-path send all'");
					YYERROR;
				}
				mode = ADDPATH_EVAL_ALL;
			} else if (!strcmp(yystack.l_mark[-3].v.string, "best")) {
				free(yystack.l_mark[-3].v.string);
				mode = ADDPATH_EVAL_BEST;
			} else if (!strcmp(yystack.l_mark[-3].v.string, "ecmp")) {
				free(yystack.l_mark[-3].v.string);
				mode = ADDPATH_EVAL_ECMP;
			} else if (!strcmp(yystack.l_mark[-3].v.string, "as-wide-best")) {
				free(yystack.l_mark[-3].v.string);
				mode = ADDPATH_EVAL_AS_WIDE;
			} else {
				yyerror("announce add-path send: "
				    "unknown mode \"%s\"", yystack.l_mark[-3].v.string);
				free(yystack.l_mark[-3].v.string);
				YYERROR;
			}
			for (i = AID_MIN; i < AID_MAX; i++) {
				if (mode != ADDPATH_EVAL_NONE) {
					if (yystack.l_mark[0].v.number)
						ap[i] |= CAPA_AP_SEND_ENFORCE;
					ap[i] |= CAPA_AP_SEND;
				} else
					ap[i] &= ~CAPA_AP_SEND;
			}
			curpeer->conf.eval.mode = mode;
			curpeer->conf.eval.extrapaths = yystack.l_mark[-2].v.number;
			curpeer->conf.eval.maxpaths = yystack.l_mark[-1].v.number;
		}
#line 7560 "parse.c"
break;
case 239:
#line 2063 "parse.y"
	{
			curpeer->conf.capabilities.policy = yystack.l_mark[0].v.number;
		}
#line 7567 "parse.c"
break;
case 240:
#line 2066 "parse.y"
	{
			curpeer->conf.capabilities.ext_msg = yystack.l_mark[0].v.number;
		}
#line 7574 "parse.c"
break;
case 241:
#line 2069 "parse.y"
	{
			curpeer->conf.capabilities.ext_nh[AID_VPN_IPv4] =
			    curpeer->conf.capabilities.ext_nh[AID_INET] = yystack.l_mark[0].v.number;
		}
#line 7582 "parse.c"
break;
case 242:
#line 2073 "parse.y"
	{
			if (strcmp(yystack.l_mark[0].v.string, "provider") == 0) {
				curpeer->conf.role = ROLE_PROVIDER;
			} else if (strcmp(yystack.l_mark[0].v.string, "rs") == 0) {
				curpeer->conf.role = ROLE_RS;
			} else if (strcmp(yystack.l_mark[0].v.string, "rs-client") == 0) {
				curpeer->conf.role = ROLE_RS_CLIENT;
			} else if (strcmp(yystack.l_mark[0].v.string, "customer") == 0) {
				curpeer->conf.role = ROLE_CUSTOMER;
			} else if (strcmp(yystack.l_mark[0].v.string, "peer") == 0) {
				curpeer->conf.role = ROLE_PEER;
			} else {
				yyerror("syntax error, one of none, provider, "
				    "rs, rs-client, customer, peer expected");
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 7605 "parse.c"
break;
case 243:
#line 2092 "parse.y"
	{
			curpeer->conf.role = ROLE_NONE;
		}
#line 7612 "parse.c"
break;
case 244:
#line 2095 "parse.y"
	{
			curpeer->conf.export_type = EXPORT_NONE;
		}
#line 7619 "parse.c"
break;
case 245:
#line 2098 "parse.y"
	{
			curpeer->conf.export_type = EXPORT_DEFAULT_ROUTE;
		}
#line 7626 "parse.c"
break;
case 246:
#line 2101 "parse.y"
	{
			if (yystack.l_mark[0].v.number)
				curpeer->conf.enforce_as = ENFORCE_AS_ON;
			else
				curpeer->conf.enforce_as = ENFORCE_AS_OFF;
		}
#line 7636 "parse.c"
break;
case 247:
#line 2107 "parse.y"
	{
			if (yystack.l_mark[0].v.number)
				curpeer->conf.enforce_local_as = ENFORCE_AS_ON;
			else
				curpeer->conf.enforce_local_as = ENFORCE_AS_OFF;
		}
#line 7646 "parse.c"
break;
case 248:
#line 2113 "parse.y"
	{
			if (yystack.l_mark[0].v.number) {
				struct filter_rule	*r;
				struct filter_set	*s;

				if ((s = calloc(1, sizeof(struct filter_set)))
				    == NULL)
					fatal(NULL);
				s->type = ACTION_SET_AS_OVERRIDE;

				r = get_rule(s->type);
				if (merge_filterset(&r->set, s) == -1)
					YYERROR;
			}
		}
#line 7665 "parse.c"
break;
case 249:
#line 2128 "parse.y"
	{
			if (yystack.l_mark[-1].v.number < 0 || yystack.l_mark[-1].v.number > UINT_MAX) {
				yyerror("bad maximum number of prefixes");
				YYERROR;
			}
			curpeer->conf.max_prefix = yystack.l_mark[-1].v.number;
			curpeer->conf.max_prefix_restart = yystack.l_mark[0].v.number;
		}
#line 7677 "parse.c"
break;
case 250:
#line 2136 "parse.y"
	{
			if (yystack.l_mark[-2].v.number < 0 || yystack.l_mark[-2].v.number > UINT_MAX) {
				yyerror("bad maximum number of prefixes");
				YYERROR;
			}
			curpeer->conf.max_out_prefix = yystack.l_mark[-2].v.number;
			curpeer->conf.max_out_prefix_restart = yystack.l_mark[0].v.number;
		}
#line 7689 "parse.c"
break;
case 251:
#line 2144 "parse.y"
	{
			if (merge_auth_conf(&curpeer->auth_conf, &yystack.l_mark[0].v.authconf) == 0)
				YYERROR;
		}
#line 7697 "parse.c"
break;
case 252:
#line 2148 "parse.y"
	{
			curpeer->conf.ttlsec = yystack.l_mark[0].v.number;
		}
#line 7704 "parse.c"
break;
case 253:
#line 2151 "parse.y"
	{
			struct filter_rule	*r;

			r = get_rule(yystack.l_mark[0].v.filter_set->type);
			if (merge_filterset(&r->set, yystack.l_mark[0].v.filter_set) == -1)
				YYERROR;
		}
#line 7715 "parse.c"
break;
case 254:
#line 2158 "parse.y"
	{
			struct filter_rule	*r;
			struct filter_set	*s;

			while ((s = TAILQ_FIRST(yystack.l_mark[-2].v.filter_set_head)) != NULL) {
				TAILQ_REMOVE(yystack.l_mark[-2].v.filter_set_head, s, entry);
				r = get_rule(s->type);
				if (merge_filterset(&r->set, s) == -1)
					YYERROR;
			}
			free(yystack.l_mark[-2].v.filter_set_head);
		}
#line 7731 "parse.c"
break;
case 256:
#line 2171 "parse.y"
	{
			if ((conf->flags & BGPD_FLAG_REFLECTOR) &&
			    conf->clusterid != 0) {
				yyerror("only one route reflector "
				    "cluster allowed");
				YYERROR;
			}
			conf->flags |= BGPD_FLAG_REFLECTOR;
			curpeer->conf.reflector_client = 1;
		}
#line 7745 "parse.c"
break;
case 257:
#line 2181 "parse.y"
	{
			if (yystack.l_mark[0].v.addr.aid != AID_INET) {
				yyerror("route reflector cluster-id must be "
				    "an IPv4 address");
				YYERROR;
			}
			if ((conf->flags & BGPD_FLAG_REFLECTOR) &&
			    conf->clusterid != ntohl(yystack.l_mark[0].v.addr.v4.s_addr)) {
				yyerror("only one route reflector "
				    "cluster allowed");
				YYERROR;
			}
			conf->flags |= BGPD_FLAG_REFLECTOR;
			curpeer->conf.reflector_client = 1;
			conf->clusterid = ntohl(yystack.l_mark[0].v.addr.v4.s_addr);
		}
#line 7765 "parse.c"
break;
case 258:
#line 2197 "parse.y"
	{
			if (strlcpy(curpeer->conf.if_depend, yystack.l_mark[0].v.string,
			    sizeof(curpeer->conf.if_depend)) >=
			    sizeof(curpeer->conf.if_depend)) {
				yyerror("interface name \"%s\" too long: "
				    "max %zu", yystack.l_mark[0].v.string,
				    sizeof(curpeer->conf.if_depend) - 1);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 7781 "parse.c"
break;
case 259:
#line 2209 "parse.y"
	{
#ifdef HAVE_CARP
			if (strlcpy(curpeer->conf.demote_group, yystack.l_mark[0].v.string,
			    sizeof(curpeer->conf.demote_group)) >=
			    sizeof(curpeer->conf.demote_group)) {
				yyerror("demote group name \"%s\" too long: "
				    "max %zu", yystack.l_mark[0].v.string,
				    sizeof(curpeer->conf.demote_group) - 1);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
			if (carp_demote_init(curpeer->conf.demote_group,
			    cmd_opts & BGPD_OPT_FORCE_DEMOTE) == -1) {
				yyerror("error initializing group \"%s\"",
				    curpeer->conf.demote_group);
				YYERROR;
			}
#else
			yyerror("carp demote not supported");
			free(yystack.l_mark[0].v.string);
			YYERROR;
#endif
		}
#line 7809 "parse.c"
break;
case 260:
#line 2233 "parse.y"
	{
			if (yystack.l_mark[0].v.number == 1)
				curpeer->conf.flags |= PEERFLAG_TRANS_AS;
			else
				curpeer->conf.flags &= ~PEERFLAG_TRANS_AS;
		}
#line 7819 "parse.c"
break;
case 261:
#line 2239 "parse.y"
	{
			if (!strcmp(yystack.l_mark[0].v.string, "updates"))
				curpeer->conf.flags |= PEERFLAG_LOG_UPDATES;
			else if (!strcmp(yystack.l_mark[0].v.string, "no"))
				curpeer->conf.flags &= ~PEERFLAG_LOG_UPDATES;
			else {
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 7834 "parse.c"
break;
case 262:
#line 2250 "parse.y"
	{
			if (yystack.l_mark[0].v.number == 1)
				curpeer->conf.flags &= ~PEERFLAG_PERMIT_AS_SET;
			else
				curpeer->conf.flags |= PEERFLAG_PERMIT_AS_SET;
		}
#line 7844 "parse.c"
break;
case 263:
#line 2256 "parse.y"
	{
			curpeer->conf.remote_port = yystack.l_mark[0].v.number;
		}
#line 7851 "parse.c"
break;
case 264:
#line 2259 "parse.y"
	{
			if (!strcmp(yystack.l_mark[0].v.string, "all"))
				curpeer->conf.flags |= PEERFLAG_EVALUATE_ALL;
			else if (!strcmp(yystack.l_mark[0].v.string, "default"))
				curpeer->conf.flags &= ~PEERFLAG_EVALUATE_ALL;
			else {
				yyerror("rde evaluate: "
				    "unknown setting \"%s\"", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 7868 "parse.c"
break;
case 265:
#line 2274 "parse.y"
	{ yyval.v.number = 0; }
#line 7873 "parse.c"
break;
case 266:
#line 2275 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 1 || yystack.l_mark[0].v.number > USHRT_MAX) {
				yyerror("restart out of range. 1 to %u minutes",
				    USHRT_MAX);
				YYERROR;
			}
			yyval.v.number = yystack.l_mark[0].v.number;
		}
#line 7885 "parse.c"
break;
case 267:
#line 2285 "parse.y"
	{ yyval.v.number = AFI_IPv4; }
#line 7890 "parse.c"
break;
case 268:
#line 2286 "parse.y"
	{ yyval.v.number = AFI_IPv6; }
#line 7895 "parse.c"
break;
case 269:
#line 2289 "parse.y"
	{ yyval.v.number = SAFI_NONE; }
#line 7900 "parse.c"
break;
case 270:
#line 2290 "parse.y"
	{ yyval.v.number = SAFI_UNICAST; }
#line 7905 "parse.c"
break;
case 271:
#line 2291 "parse.y"
	{ yyval.v.number = SAFI_MPLSVPN; }
#line 7910 "parse.c"
break;
case 272:
#line 2292 "parse.y"
	{ yyval.v.number = SAFI_FLOWSPEC; }
#line 7915 "parse.c"
break;
case 273:
#line 2295 "parse.y"
	{ yyval.v.number = 1; }
#line 7920 "parse.c"
break;
case 274:
#line 2296 "parse.y"
	{ yyval.v.number = 0; }
#line 7925 "parse.c"
break;
case 275:
#line 2299 "parse.y"
	{
			memset(&yyval.v.authconf, 0, sizeof(yyval.v.authconf));
			if (strlcpy(yyval.v.authconf.md5key, yystack.l_mark[0].v.string, sizeof(yyval.v.authconf.md5key)) >=
			    sizeof(yyval.v.authconf.md5key)) {
				yyerror("tcp md5sig password too long: max %zu",
				    sizeof(yyval.v.authconf.md5key) - 1);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			yyval.v.authconf.method = AUTH_MD5SIG;
			yyval.v.authconf.md5key_len = strlen(yystack.l_mark[0].v.string);
			free(yystack.l_mark[0].v.string);
		}
#line 7942 "parse.c"
break;
case 276:
#line 2312 "parse.y"
	{
			memset(&yyval.v.authconf, 0, sizeof(yyval.v.authconf));
			if (str2key(yystack.l_mark[0].v.string, yyval.v.authconf.md5key, sizeof(yyval.v.authconf.md5key)) == -1) {
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			yyval.v.authconf.method = AUTH_MD5SIG;
			yyval.v.authconf.md5key_len = strlen(yystack.l_mark[0].v.string) / 2;
			free(yystack.l_mark[0].v.string);
		}
#line 7956 "parse.c"
break;
case 277:
#line 2322 "parse.y"
	{
			memset(&yyval.v.authconf, 0, sizeof(yyval.v.authconf));
			if (yystack.l_mark[-1].v.number)
				yyval.v.authconf.method = AUTH_IPSEC_IKE_ESP;
			else
				yyval.v.authconf.method = AUTH_IPSEC_IKE_AH;
		}
#line 7967 "parse.c"
break;
case 278:
#line 2329 "parse.y"
	{
			enum auth_alg	auth_alg;
			uint8_t		keylen;

			memset(&yyval.v.authconf, 0, sizeof(yyval.v.authconf));
			if (!strcmp(yystack.l_mark[-2].v.string, "sha1")) {
				auth_alg = AUTH_AALG_SHA1HMAC;
				keylen = 20;
			} else if (!strcmp(yystack.l_mark[-2].v.string, "md5")) {
				auth_alg = AUTH_AALG_MD5HMAC;
				keylen = 16;
			} else {
				yyerror("unknown auth algorithm \"%s\"", yystack.l_mark[-2].v.string);
				free(yystack.l_mark[-2].v.string);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-2].v.string);

			if (strlen(yystack.l_mark[-1].v.string) / 2 != keylen) {
				yyerror("auth key len: must be %u bytes, "
				    "is %zu bytes", keylen, strlen(yystack.l_mark[-1].v.string) / 2);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}

			if (yystack.l_mark[-6].v.number)
				yyval.v.authconf.method = AUTH_IPSEC_MANUAL_ESP;
			else {
				if (yystack.l_mark[0].v.encspec.enc_alg) {
					yyerror("\"ipsec ah\" doesn't take "
					    "encryption keys");
					free(yystack.l_mark[-1].v.string);
					YYERROR;
				}
				yyval.v.authconf.method = AUTH_IPSEC_MANUAL_AH;
			}

			if (yystack.l_mark[-3].v.number <= SPI_RESERVED_MAX || yystack.l_mark[-3].v.number > UINT_MAX) {
				yyerror("bad spi number %lld", yystack.l_mark[-3].v.number);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}

			if (yystack.l_mark[-5].v.number == 1) {
				if (str2key(yystack.l_mark[-1].v.string, yyval.v.authconf.auth_key_in,
				    sizeof(yyval.v.authconf.auth_key_in)) == -1) {
					free(yystack.l_mark[-1].v.string);
					YYERROR;
				}
				yyval.v.authconf.spi_in = yystack.l_mark[-3].v.number;
				yyval.v.authconf.auth_alg_in = auth_alg;
				yyval.v.authconf.enc_alg_in = yystack.l_mark[0].v.encspec.enc_alg;
				memcpy(&yyval.v.authconf.enc_key_in, &yystack.l_mark[0].v.encspec.enc_key,
				    sizeof(yyval.v.authconf.enc_key_in));
				yyval.v.authconf.enc_keylen_in = yystack.l_mark[0].v.encspec.enc_key_len;
				yyval.v.authconf.auth_keylen_in = keylen;
			} else {
				if (str2key(yystack.l_mark[-1].v.string, yyval.v.authconf.auth_key_out,
				    sizeof(yyval.v.authconf.auth_key_out)) == -1) {
					free(yystack.l_mark[-1].v.string);
					YYERROR;
				}
				yyval.v.authconf.spi_out = yystack.l_mark[-3].v.number;
				yyval.v.authconf.auth_alg_out = auth_alg;
				yyval.v.authconf.enc_alg_out = yystack.l_mark[0].v.encspec.enc_alg;
				memcpy(&yyval.v.authconf.enc_key_out, &yystack.l_mark[0].v.encspec.enc_key,
				    sizeof(yyval.v.authconf.enc_key_out));
				yyval.v.authconf.enc_keylen_out = yystack.l_mark[0].v.encspec.enc_key_len;
				yyval.v.authconf.auth_keylen_out = keylen;
			}
			free(yystack.l_mark[-1].v.string);
		}
#line 8044 "parse.c"
break;
case 279:
#line 2404 "parse.y"
	{ yyval.v.number = 1; }
#line 8049 "parse.c"
break;
case 280:
#line 2405 "parse.y"
	{ yyval.v.number = 0; }
#line 8054 "parse.c"
break;
case 281:
#line 2408 "parse.y"
	{
			memset(&yyval.v.encspec, 0, sizeof(yyval.v.encspec));
		}
#line 8061 "parse.c"
break;
case 282:
#line 2411 "parse.y"
	{
			memset(&yyval.v.encspec, 0, sizeof(yyval.v.encspec));
			if (!strcmp(yystack.l_mark[-1].v.string, "3des") || !strcmp(yystack.l_mark[-1].v.string, "3des-cbc")) {
				yyval.v.encspec.enc_alg = AUTH_EALG_3DESCBC;
				yyval.v.encspec.enc_key_len = 21; /* XXX verify */
			} else if (!strcmp(yystack.l_mark[-1].v.string, "aes") ||
			    !strcmp(yystack.l_mark[-1].v.string, "aes-128-cbc")) {
				yyval.v.encspec.enc_alg = AUTH_EALG_AES;
				yyval.v.encspec.enc_key_len = 16;
			} else {
				yyerror("unknown enc algorithm \"%s\"", yystack.l_mark[-1].v.string);
				free(yystack.l_mark[-1].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-1].v.string);

			if (strlen(yystack.l_mark[0].v.string) / 2 != yyval.v.encspec.enc_key_len) {
				yyerror("enc key length wrong: should be %u "
				    "bytes, is %zu bytes",
				    yyval.v.encspec.enc_key_len * 2, strlen(yystack.l_mark[0].v.string));
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}

			if (str2key(yystack.l_mark[0].v.string, yyval.v.encspec.enc_key, sizeof(yyval.v.encspec.enc_key)) == -1) {
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 8096 "parse.c"
break;
case 283:
#line 2446 "parse.y"
	{
			struct filter_rule	 r;
			struct filter_rib_l	 *rb, *rbnext;

			memset(&r, 0, sizeof(r));
			r.action = yystack.l_mark[-6].v.u8;
			r.quick = yystack.l_mark[-5].v.u8;
			r.dir = yystack.l_mark[-3].v.u8;
			if (yystack.l_mark[-4].v.filter_rib) {
				if (r.dir != DIR_IN) {
					yyerror("rib only allowed on \"from\" "
					    "rules.");

					for (rb = yystack.l_mark[-4].v.filter_rib; rb != NULL; rb = rbnext) {
						rbnext = rb->next;
						free(rb);
					}
					YYERROR;
				}
			}
			if (expand_rule(&r, yystack.l_mark[-4].v.filter_rib, yystack.l_mark[-2].v.filter_peers, &yystack.l_mark[-1].v.filter_match, yystack.l_mark[0].v.filter_set_head) == -1)
				YYERROR;
		}
#line 8123 "parse.c"
break;
case 284:
#line 2471 "parse.y"
	{ yyval.v.u8 = ACTION_ALLOW; }
#line 8128 "parse.c"
break;
case 285:
#line 2472 "parse.y"
	{ yyval.v.u8 = ACTION_DENY; }
#line 8133 "parse.c"
break;
case 286:
#line 2473 "parse.y"
	{ yyval.v.u8 = ACTION_NONE; }
#line 8138 "parse.c"
break;
case 287:
#line 2476 "parse.y"
	{ yyval.v.u8 = 0; }
#line 8143 "parse.c"
break;
case 288:
#line 2477 "parse.y"
	{ yyval.v.u8 = 1; }
#line 8148 "parse.c"
break;
case 289:
#line 2480 "parse.y"
	{ yyval.v.u8 = DIR_IN; }
#line 8153 "parse.c"
break;
case 290:
#line 2481 "parse.y"
	{ yyval.v.u8 = DIR_OUT; }
#line 8158 "parse.c"
break;
case 291:
#line 2484 "parse.y"
	{ yyval.v.filter_rib = NULL; }
#line 8163 "parse.c"
break;
case 292:
#line 2485 "parse.y"
	{ yyval.v.filter_rib = yystack.l_mark[0].v.filter_rib; }
#line 8168 "parse.c"
break;
case 293:
#line 2486 "parse.y"
	{ yyval.v.filter_rib = yystack.l_mark[-2].v.filter_rib; }
#line 8173 "parse.c"
break;
case 294:
#line 2488 "parse.y"
	{ yyval.v.filter_rib = yystack.l_mark[0].v.filter_rib; }
#line 8178 "parse.c"
break;
case 295:
#line 2489 "parse.y"
	{
			yystack.l_mark[0].v.filter_rib->next = yystack.l_mark[-2].v.filter_rib;
			yyval.v.filter_rib = yystack.l_mark[0].v.filter_rib;
		}
#line 8186 "parse.c"
break;
case 296:
#line 2495 "parse.y"
	{
			if (!find_rib(yystack.l_mark[0].v.string)) {
				yyerror("rib \"%s\" does not exist.", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			if ((yyval.v.filter_rib = calloc(1, sizeof(struct filter_rib_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_rib->next = NULL;
			if (strlcpy(yyval.v.filter_rib->name, yystack.l_mark[0].v.string, sizeof(yyval.v.filter_rib->name)) >=
			    sizeof(yyval.v.filter_rib->name)) {
				yyerror("rib name \"%s\" too long: "
				    "max %zu", yystack.l_mark[0].v.string, sizeof(yyval.v.filter_rib->name) - 1);
				free(yystack.l_mark[0].v.string);
				free(yyval.v.filter_rib);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 8210 "parse.c"
break;
case 298:
#line 2518 "parse.y"
	{ yyval.v.filter_peers = yystack.l_mark[-2].v.filter_peers; }
#line 8215 "parse.c"
break;
case 299:
#line 2521 "parse.y"
	{ yyval.v.filter_peers = yystack.l_mark[0].v.filter_peers; }
#line 8220 "parse.c"
break;
case 300:
#line 2522 "parse.y"
	{
			yystack.l_mark[0].v.filter_peers->next = yystack.l_mark[-2].v.filter_peers;
			yyval.v.filter_peers = yystack.l_mark[0].v.filter_peers;
		}
#line 8228 "parse.c"
break;
case 301:
#line 2528 "parse.y"
	{
			if ((yyval.v.filter_peers = calloc(1, sizeof(struct filter_peers_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_peers->p.peerid = yyval.v.filter_peers->p.groupid = 0;
			yyval.v.filter_peers->next = NULL;
		}
#line 8239 "parse.c"
break;
case 302:
#line 2535 "parse.y"
	{
			struct peer *p;

			if ((yyval.v.filter_peers = calloc(1, sizeof(struct filter_peers_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_peers->p.remote_as = yyval.v.filter_peers->p.groupid = yyval.v.filter_peers->p.peerid = 0;
			yyval.v.filter_peers->next = NULL;
			RB_FOREACH(p, peer_head, new_peers)
				if (!memcmp(&p->conf.remote_addr,
				    &yystack.l_mark[0].v.addr, sizeof(p->conf.remote_addr))) {
					yyval.v.filter_peers->p.peerid = p->conf.id;
					break;
				}
			if (yyval.v.filter_peers->p.peerid == 0) {
				yyerror("no such peer: %s", log_addr(&yystack.l_mark[0].v.addr));
				free(yyval.v.filter_peers);
				YYERROR;
			}
		}
#line 8263 "parse.c"
break;
case 303:
#line 2555 "parse.y"
	{
			if ((yyval.v.filter_peers = calloc(1, sizeof(struct filter_peers_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_peers->p.groupid = yyval.v.filter_peers->p.peerid = 0;
			yyval.v.filter_peers->p.remote_as = yystack.l_mark[0].v.number;
		}
#line 8274 "parse.c"
break;
case 304:
#line 2562 "parse.y"
	{
			struct peer *p;

			if ((yyval.v.filter_peers = calloc(1, sizeof(struct filter_peers_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_peers->p.remote_as = yyval.v.filter_peers->p.peerid = 0;
			yyval.v.filter_peers->next = NULL;
			RB_FOREACH(p, peer_head, new_peers)
				if (!strcmp(p->conf.group, yystack.l_mark[0].v.string)) {
					yyval.v.filter_peers->p.groupid = p->conf.groupid;
					break;
				}
			if (yyval.v.filter_peers->p.groupid == 0) {
				yyerror("no such group: \"%s\"", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				free(yyval.v.filter_peers);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 8299 "parse.c"
break;
case 305:
#line 2583 "parse.y"
	{
			if ((yyval.v.filter_peers = calloc(1, sizeof(struct filter_peers_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_peers->p.ebgp = 1;
		}
#line 8309 "parse.c"
break;
case 306:
#line 2589 "parse.y"
	{
			if ((yyval.v.filter_peers = calloc(1, sizeof(struct filter_peers_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_peers->p.ibgp = 1;
		}
#line 8319 "parse.c"
break;
case 307:
#line 2597 "parse.y"
	{
			if (yystack.l_mark[0].v.prefixlen.op == OP_NONE) {
				yystack.l_mark[0].v.prefixlen.op = OP_RANGE;
				yystack.l_mark[0].v.prefixlen.len_min = 0;
				yystack.l_mark[0].v.prefixlen.len_max = -1;
			}
			if ((yyval.v.filter_prefix = calloc(1, sizeof(struct filter_prefix_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_prefix->p.addr.aid = AID_INET;
			if (merge_prefixspec(&yyval.v.filter_prefix->p, &yystack.l_mark[0].v.prefixlen) == -1) {
				free(yyval.v.filter_prefix);
				YYERROR;
			}
		}
#line 8338 "parse.c"
break;
case 308:
#line 2612 "parse.y"
	{
			if (yystack.l_mark[0].v.prefixlen.op == OP_NONE) {
				yystack.l_mark[0].v.prefixlen.op = OP_RANGE;
				yystack.l_mark[0].v.prefixlen.len_min = 0;
				yystack.l_mark[0].v.prefixlen.len_max = -1;
			}
			if ((yyval.v.filter_prefix = calloc(1, sizeof(struct filter_prefix_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_prefix->p.addr.aid = AID_INET6;
			if (merge_prefixspec(&yyval.v.filter_prefix->p, &yystack.l_mark[0].v.prefixlen) == -1) {
				free(yyval.v.filter_prefix);
				YYERROR;
			}
		}
#line 8357 "parse.c"
break;
case 309:
#line 2627 "parse.y"
	{ yyval.v.filter_prefix = yystack.l_mark[0].v.filter_prefix; }
#line 8362 "parse.c"
break;
case 310:
#line 2628 "parse.y"
	{ yyval.v.filter_prefix = yystack.l_mark[-1].v.filter_prefix; }
#line 8367 "parse.c"
break;
case 312:
#line 2632 "parse.y"
	{ yyval.v.filter_prefix = yystack.l_mark[-1].v.filter_prefix; }
#line 8372 "parse.c"
break;
case 313:
#line 2634 "parse.y"
	{
			struct filter_prefix_l	*p;

			/* merge, both can be lists */
			for (p = yystack.l_mark[-2].v.filter_prefix; p != NULL && p->next != NULL; p = p->next)
				;	/* nothing */
			if (p != NULL)
				p->next = yystack.l_mark[0].v.filter_prefix;
			yyval.v.filter_prefix = yystack.l_mark[-2].v.filter_prefix;
		}
#line 8386 "parse.c"
break;
case 314:
#line 2645 "parse.y"
	{ yyval.v.filter_prefix = yystack.l_mark[0].v.filter_prefix; }
#line 8391 "parse.c"
break;
case 315:
#line 2646 "parse.y"
	{
			yystack.l_mark[0].v.filter_prefix->next = yystack.l_mark[-2].v.filter_prefix;
			yyval.v.filter_prefix = yystack.l_mark[0].v.filter_prefix;
		}
#line 8399 "parse.c"
break;
case 316:
#line 2652 "parse.y"
	{
			if ((yyval.v.filter_prefix = calloc(1, sizeof(struct filter_prefix_l))) ==
			    NULL)
				fatal(NULL);
			memcpy(&yyval.v.filter_prefix->p.addr, &yystack.l_mark[-1].v.prefix.prefix,
			    sizeof(yyval.v.filter_prefix->p.addr));
			yyval.v.filter_prefix->p.len = yystack.l_mark[-1].v.prefix.len;

			if (merge_prefixspec(&yyval.v.filter_prefix->p, &yystack.l_mark[0].v.prefixlen) == -1) {
				free(yyval.v.filter_prefix);
				YYERROR;
			}
		}
#line 8416 "parse.c"
break;
case 318:
#line 2668 "parse.y"
	{ yyval.v.filter_as = yystack.l_mark[-1].v.filter_as; }
#line 8421 "parse.c"
break;
case 320:
#line 2672 "parse.y"
	{
			struct filter_as_l	*a;

			/* merge, both can be lists */
			for (a = yystack.l_mark[-2].v.filter_as; a != NULL && a->next != NULL; a = a->next)
				;	/* nothing */
			if (a != NULL)
				a->next = yystack.l_mark[0].v.filter_as;
			yyval.v.filter_as = yystack.l_mark[-2].v.filter_as;
		}
#line 8435 "parse.c"
break;
case 321:
#line 2684 "parse.y"
	{
			yyval.v.filter_as = yystack.l_mark[0].v.filter_as;
			yyval.v.filter_as->a.type = yystack.l_mark[-1].v.u8;
		}
#line 8443 "parse.c"
break;
case 322:
#line 2688 "parse.y"
	{
			struct filter_as_l	*a;

			yyval.v.filter_as = yystack.l_mark[-1].v.filter_as;
			for (a = yyval.v.filter_as; a != NULL; a = a->next)
				a->a.type = yystack.l_mark[-3].v.u8;
		}
#line 8454 "parse.c"
break;
case 323:
#line 2695 "parse.y"
	{
			if (as_sets_lookup(&conf->as_sets, yystack.l_mark[0].v.string) == NULL) {
				yyerror("as-set \"%s\" not defined", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			if ((yyval.v.filter_as = calloc(1, sizeof(struct filter_as_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_as->a.type = yystack.l_mark[-2].v.u8;
			yyval.v.filter_as->a.flags = AS_FLAG_AS_SET_NAME;
			if (strlcpy(yyval.v.filter_as->a.name, yystack.l_mark[0].v.string, sizeof(yyval.v.filter_as->a.name)) >=
			    sizeof(yyval.v.filter_as->a.name)) {
				yyerror("as-set name \"%s\" too long: "
				    "max %zu", yystack.l_mark[0].v.string, sizeof(yyval.v.filter_as->a.name) - 1);
				free(yystack.l_mark[0].v.string);
				free(yyval.v.filter_as);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 8479 "parse.c"
break;
case 325:
#line 2719 "parse.y"
	{ yyval.v.filter_as = yystack.l_mark[-1].v.filter_as; }
#line 8484 "parse.c"
break;
case 326:
#line 2721 "parse.y"
	{
			struct filter_as_l	*a;

			/* merge, both can be lists */
			for (a = yystack.l_mark[-2].v.filter_as; a != NULL && a->next != NULL; a = a->next)
				;	/* nothing */
			if (a != NULL)
				a->next = yystack.l_mark[0].v.filter_as;
			yyval.v.filter_as = yystack.l_mark[-2].v.filter_as;
		}
#line 8498 "parse.c"
break;
case 328:
#line 2734 "parse.y"
	{
			yystack.l_mark[0].v.filter_as->next = yystack.l_mark[-2].v.filter_as;
			yyval.v.filter_as = yystack.l_mark[0].v.filter_as;
		}
#line 8506 "parse.c"
break;
case 329:
#line 2740 "parse.y"
	{
			if ((yyval.v.filter_as = calloc(1, sizeof(struct filter_as_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_as->a.as_min = yystack.l_mark[0].v.number;
			yyval.v.filter_as->a.as_max = yystack.l_mark[0].v.number;
			yyval.v.filter_as->a.op = OP_EQ;
		}
#line 8518 "parse.c"
break;
case 330:
#line 2748 "parse.y"
	{
			if ((yyval.v.filter_as = calloc(1, sizeof(struct filter_as_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_as->a.flags = AS_FLAG_NEIGHBORAS;
		}
#line 8528 "parse.c"
break;
case 331:
#line 2754 "parse.y"
	{
			if ((yyval.v.filter_as = calloc(1, sizeof(struct filter_as_l))) ==
			    NULL)
				fatal(NULL);
			yyval.v.filter_as->a.op = yystack.l_mark[-1].v.u8;
			yyval.v.filter_as->a.as_min = yystack.l_mark[0].v.number;
			yyval.v.filter_as->a.as_max = yystack.l_mark[0].v.number;
		}
#line 8540 "parse.c"
break;
case 332:
#line 2762 "parse.y"
	{
			if ((yyval.v.filter_as = calloc(1, sizeof(struct filter_as_l))) ==
			    NULL)
				fatal(NULL);
			if (yystack.l_mark[-2].v.number >= yystack.l_mark[0].v.number) {
				yyerror("start AS is bigger than end");
				YYERROR;
			}
			yyval.v.filter_as->a.op = yystack.l_mark[-1].v.u8;
			yyval.v.filter_as->a.as_min = yystack.l_mark[-2].v.number;
			yyval.v.filter_as->a.as_max = yystack.l_mark[0].v.number;
		}
#line 8556 "parse.c"
break;
case 333:
#line 2776 "parse.y"
	{
			memset(&yyval.v.filter_match, 0, sizeof(yyval.v.filter_match));
		}
#line 8563 "parse.c"
break;
case 334:
#line 2779 "parse.y"
	{
			memset(&fmopts, 0, sizeof(fmopts));
		}
#line 8570 "parse.c"
break;
case 335:
#line 2782 "parse.y"
	{
			memcpy(&yyval.v.filter_match, &fmopts, sizeof(yyval.v.filter_match));
		}
#line 8577 "parse.c"
break;
case 338:
#line 2791 "parse.y"
	{
			if (fmopts.prefix_l != NULL) {
				yyerror("\"prefix\" already specified");
				YYERROR;
			}
			if (fmopts.m.prefixset.name[0] != '\0') {
				yyerror("\"prefix-set\" already specified, "
				    "cannot be used with \"prefix\" in the "
				    "same filter rule");
				YYERROR;
			}
			fmopts.prefix_l = yystack.l_mark[0].v.filter_prefix;
		}
#line 8594 "parse.c"
break;
case 339:
#line 2804 "parse.y"
	{
			if (fmopts.as_l != NULL) {
				yyerror("AS filters already specified");
				YYERROR;
			}
			fmopts.as_l = yystack.l_mark[0].v.filter_as;
		}
#line 8605 "parse.c"
break;
case 340:
#line 2811 "parse.y"
	{
			if (fmopts.m.aslen.type != ASLEN_NONE) {
				yyerror("AS length filters already specified");
				YYERROR;
			}
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > UINT_MAX) {
				yyerror("bad max-as-len %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			fmopts.m.aslen.type = ASLEN_MAX;
			fmopts.m.aslen.aslen = yystack.l_mark[0].v.number;
		}
#line 8621 "parse.c"
break;
case 341:
#line 2823 "parse.y"
	{
			if (fmopts.m.aslen.type != ASLEN_NONE) {
				yyerror("AS length filters already specified");
				YYERROR;
			}
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > UINT_MAX) {
				yyerror("bad max-as-seq %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			fmopts.m.aslen.type = ASLEN_SEQ;
			fmopts.m.aslen.aslen = yystack.l_mark[0].v.number;
		}
#line 8637 "parse.c"
break;
case 342:
#line 2835 "parse.y"
	{
			int i;
			for (i = 0; i < MAX_COMM_MATCH; i++) {
				if (fmopts.m.community[i].flags == 0)
					break;
			}
			if (i >= MAX_COMM_MATCH) {
				yyerror("too many \"community\" filters "
				    "specified");
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			if (parsecommunity(&fmopts.m.community[i], yystack.l_mark[-1].v.u8, yystack.l_mark[0].v.string) ==
			    -1) {
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 8660 "parse.c"
break;
case 343:
#line 2854 "parse.y"
	{
			int i;
			for (i = 0; i < MAX_COMM_MATCH; i++) {
				if (fmopts.m.community[i].flags == 0)
					break;
			}
			if (i >= MAX_COMM_MATCH) {
				yyerror("too many \"community\" filters "
				    "specified");
				free(yystack.l_mark[-1].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			if (parseextcommunity(&fmopts.m.community[i],
			    yystack.l_mark[-1].v.string, yystack.l_mark[0].v.string) == -1) {
				free(yystack.l_mark[-1].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[-1].v.string);
			free(yystack.l_mark[0].v.string);
		}
#line 8686 "parse.c"
break;
case 344:
#line 2876 "parse.y"
	{
			int i;
			for (i = 0; i < MAX_COMM_MATCH; i++) {
				if (fmopts.m.community[i].flags == 0)
					break;
			}
			if (i >= MAX_COMM_MATCH) {
				yyerror("too many \"community\" filters "
				    "specified");
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			if (parseextcommunity(&fmopts.m.community[i],
			    "ovs", yystack.l_mark[0].v.string) == -1) {
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 8709 "parse.c"
break;
case 345:
#line 2895 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT16_MAX) {
				yyerror("bad max-comunities %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if (fmopts.m.maxcomm != 0) {
				yyerror("%s already specified",
				    "max-communities");
				YYERROR;
			}
			/*
			 * Offset by 1 since 0 means not used.
			 * The match function then uses >= to compensate.
			 */
			fmopts.m.maxcomm = yystack.l_mark[0].v.number + 1;
		}
#line 8729 "parse.c"
break;
case 346:
#line 2911 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT16_MAX) {
				yyerror("bad max-ext-communities %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if (fmopts.m.maxextcomm != 0) {
				yyerror("%s already specified",
				    "max-ext-communities");
				YYERROR;
			}
			fmopts.m.maxextcomm = yystack.l_mark[0].v.number + 1;
		}
#line 8745 "parse.c"
break;
case 347:
#line 2923 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT16_MAX) {
				yyerror("bad max-large-communities %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if (fmopts.m.maxlargecomm != 0) {
				yyerror("%s already specified",
				    "max-large-communities");
				YYERROR;
			}
			fmopts.m.maxlargecomm = yystack.l_mark[0].v.number + 1;
		}
#line 8761 "parse.c"
break;
case 348:
#line 2935 "parse.y"
	{
			if (fmopts.m.nexthop.flags) {
				yyerror("nexthop already specified");
				YYERROR;
			}
			fmopts.m.nexthop.addr = yystack.l_mark[0].v.addr;
			fmopts.m.nexthop.flags = FILTER_NEXTHOP_ADDR;
		}
#line 8773 "parse.c"
break;
case 349:
#line 2943 "parse.y"
	{
			if (fmopts.m.nexthop.flags) {
				yyerror("nexthop already specified");
				YYERROR;
			}
			fmopts.m.nexthop.flags = FILTER_NEXTHOP_NEIGHBOR;
		}
#line 8784 "parse.c"
break;
case 350:
#line 2950 "parse.y"
	{
			struct prefixset *ps;
			if (fmopts.prefix_l != NULL) {
				yyerror("\"prefix\" already specified, cannot "
				    "be used with \"prefix-set\" in the same "
				    "filter rule");
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			if (fmopts.m.prefixset.name[0] != '\0') {
				yyerror("prefix-set filter already specified");
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			if ((ps = find_prefixset(yystack.l_mark[-1].v.string, &conf->prefixsets))
			    == NULL) {
				yyerror("prefix-set '%s' not defined", yystack.l_mark[-1].v.string);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			if (strlcpy(fmopts.m.prefixset.name, yystack.l_mark[-1].v.string,
			    sizeof(fmopts.m.prefixset.name)) >=
			    sizeof(fmopts.m.prefixset.name)) {
				yyerror("prefix-set name too long");
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			if (!(yystack.l_mark[0].v.prefixlen.op == OP_NONE ||
			    (yystack.l_mark[0].v.prefixlen.op == OP_RANGE &&
			     yystack.l_mark[0].v.prefixlen.len_min == -1 && yystack.l_mark[0].v.prefixlen.len_max == -1))) {
				yyerror("prefix-sets can only use option "
				    "or-longer");
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			if (yystack.l_mark[0].v.prefixlen.op == OP_RANGE &&
			    ps->sflags & PREFIXSET_FLAG_OPS) {
				yyerror("prefix-set %s contains prefixlen "
				    "operators and cannot be used with an "
				    "or-longer filter", yystack.l_mark[-1].v.string);
				free(yystack.l_mark[-1].v.string);
				YYERROR;
			}
			if (yystack.l_mark[0].v.prefixlen.op == OP_RANGE && yystack.l_mark[0].v.prefixlen.len_min == -1 &&
			    yystack.l_mark[0].v.prefixlen.len_min == -1)
				fmopts.m.prefixset.flags |=
				    PREFIXSET_FLAG_LONGER;
			fmopts.m.prefixset.flags |= PREFIXSET_FLAG_FILTER;
			free(yystack.l_mark[-1].v.string);
		}
#line 8838 "parse.c"
break;
case 351:
#line 3000 "parse.y"
	{
			if (fmopts.m.originset.name[0] != '\0') {
				yyerror("origin-set filter already specified");
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			if (find_prefixset(yystack.l_mark[0].v.string, &conf->originsets) == NULL) {
				yyerror("origin-set '%s' not defined", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			if (strlcpy(fmopts.m.originset.name, yystack.l_mark[0].v.string,
			    sizeof(fmopts.m.originset.name)) >=
			    sizeof(fmopts.m.originset.name)) {
				yyerror("origin-set name too long");
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 8862 "parse.c"
break;
case 352:
#line 3020 "parse.y"
	{
			if (fmopts.m.ovs.is_set) {
				yyerror("ovs filter already specified");
				YYERROR;
			}
			fmopts.m.ovs.validity = yystack.l_mark[-1].v.number;
			fmopts.m.ovs.priority_set = yystack.l_mark[0].v.priority.set;
			fmopts.m.ovs.priority = yystack.l_mark[0].v.priority.val;
			fmopts.m.ovs.is_set = 1;
		}
#line 8876 "parse.c"
break;
case 353:
#line 3030 "parse.y"
	{
			if (fmopts.m.avs.is_set) {
				yyerror("avs filter already specified");
				YYERROR;
			}
			fmopts.m.avs.validity = yystack.l_mark[0].v.number;
			fmopts.m.avs.is_set = 1;
		}
#line 8888 "parse.c"
break;
case 354:
#line 3040 "parse.y"
	{ memset(&yyval.v.prefixlen, 0, sizeof(yyval.v.prefixlen)); }
#line 8893 "parse.c"
break;
case 355:
#line 3041 "parse.y"
	{
			memset(&yyval.v.prefixlen, 0, sizeof(yyval.v.prefixlen));
			yyval.v.prefixlen.op = OP_RANGE;
			yyval.v.prefixlen.len_min = -1;
			yyval.v.prefixlen.len_max = -1;
		}
#line 8903 "parse.c"
break;
case 356:
#line 3047 "parse.y"
	{
			memset(&yyval.v.prefixlen, 0, sizeof(yyval.v.prefixlen));
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > 128) {
				yyerror("prefixlen must be >= 0 and <= 128");
				YYERROR;
			}

			yyval.v.prefixlen.op = OP_RANGE;
			yyval.v.prefixlen.len_min = -1;
			yyval.v.prefixlen.len_max = yystack.l_mark[0].v.number;
		}
#line 8918 "parse.c"
break;
case 357:
#line 3058 "parse.y"
	{
			int min, max;

			memset(&yyval.v.prefixlen, 0, sizeof(yyval.v.prefixlen));
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > 128) {
				yyerror("prefixlen must be >= 0 and <= 128");
				YYERROR;
			}
			/*
			 * convert the unary operation into the equivalent
			 * range check
			 */
			yyval.v.prefixlen.op = OP_RANGE;

			switch (yystack.l_mark[-1].v.u8) {
			case OP_NE:
				yyval.v.prefixlen.op = yystack.l_mark[-1].v.u8;
			case OP_EQ:
				min = max = yystack.l_mark[0].v.number;
				break;
			case OP_LT:
				if (yystack.l_mark[0].v.number == 0) {
					yyerror("prefixlen must be > 0");
					YYERROR;
				}
				yystack.l_mark[0].v.number -= 1;
			case OP_LE:
				min = -1;
				max = yystack.l_mark[0].v.number;
				break;
			case OP_GT:
				yystack.l_mark[0].v.number += 1;
			case OP_GE:
				min = yystack.l_mark[0].v.number;
				max = -1;
				break;
			default:
				yyerror("unknown prefixlen operation");
				YYERROR;
			}
			yyval.v.prefixlen.len_min = min;
			yyval.v.prefixlen.len_max = max;
		}
#line 8965 "parse.c"
break;
case 358:
#line 3101 "parse.y"
	{
			memset(&yyval.v.prefixlen, 0, sizeof(yyval.v.prefixlen));
			if (yystack.l_mark[-2].v.number < 0 || yystack.l_mark[-2].v.number > 128 || yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > 128) {
				yyerror("prefixlen must be < 128");
				YYERROR;
			}
			if (yystack.l_mark[-2].v.number > yystack.l_mark[0].v.number) {
				yyerror("start prefixlen is bigger than end");
				YYERROR;
			}
			yyval.v.prefixlen.op = yystack.l_mark[-1].v.u8;
			yyval.v.prefixlen.len_min = yystack.l_mark[-2].v.number;
			yyval.v.prefixlen.len_max = yystack.l_mark[0].v.number;
		}
#line 8983 "parse.c"
break;
case 359:
#line 3117 "parse.y"
	{ yyval.v.u8 = AS_ALL; }
#line 8988 "parse.c"
break;
case 360:
#line 3118 "parse.y"
	{ yyval.v.u8 = AS_SOURCE; }
#line 8993 "parse.c"
break;
case 361:
#line 3119 "parse.y"
	{ yyval.v.u8 = AS_TRANSIT; }
#line 8998 "parse.c"
break;
case 362:
#line 3120 "parse.y"
	{ yyval.v.u8 = AS_PEER; }
#line 9003 "parse.c"
break;
case 363:
#line 3123 "parse.y"
	{ yyval.v.filter_set_head = NULL; }
#line 9008 "parse.c"
break;
case 364:
#line 3124 "parse.y"
	{
			if ((yyval.v.filter_set_head = calloc(1, sizeof(struct filter_set_head))) ==
			    NULL)
				fatal(NULL);
			TAILQ_INIT(yyval.v.filter_set_head);
			TAILQ_INSERT_TAIL(yyval.v.filter_set_head, yystack.l_mark[0].v.filter_set, entry);
		}
#line 9019 "parse.c"
break;
case 365:
#line 3131 "parse.y"
	{ yyval.v.filter_set_head = yystack.l_mark[-2].v.filter_set_head; }
#line 9024 "parse.c"
break;
case 366:
#line 3134 "parse.y"
	{
			yyval.v.filter_set_head = yystack.l_mark[-2].v.filter_set_head;
			if (merge_filterset(yyval.v.filter_set_head, yystack.l_mark[0].v.filter_set) == 1)
				YYERROR;
		}
#line 9033 "parse.c"
break;
case 367:
#line 3139 "parse.y"
	{
			if ((yyval.v.filter_set_head = calloc(1, sizeof(struct filter_set_head))) ==
			    NULL)
				fatal(NULL);
			TAILQ_INIT(yyval.v.filter_set_head);
			TAILQ_INSERT_TAIL(yyval.v.filter_set_head, yystack.l_mark[0].v.filter_set, entry);
		}
#line 9044 "parse.c"
break;
case 368:
#line 3148 "parse.y"
	{ yyval.v.u8 = COMMUNITY_TYPE_BASIC; }
#line 9049 "parse.c"
break;
case 369:
#line 3149 "parse.y"
	{ yyval.v.u8 = COMMUNITY_TYPE_LARGE; }
#line 9054 "parse.c"
break;
case 370:
#line 3152 "parse.y"
	{ yyval.v.u8 = 0; }
#line 9059 "parse.c"
break;
case 371:
#line 3153 "parse.y"
	{ yyval.v.u8 = 1; }
#line 9064 "parse.c"
break;
case 372:
#line 3156 "parse.y"
	{ yyval.v.number = 0; }
#line 9069 "parse.c"
break;
case 373:
#line 3157 "parse.y"
	{ yyval.v.number = 2; }
#line 9074 "parse.c"
break;
case 374:
#line 3160 "parse.y"
	{ yyval.v.number = yystack.l_mark[0].v.number; }
#line 9079 "parse.c"
break;
case 375:
#line 3161 "parse.y"
	{ yyval.v.number = 2; }
#line 9084 "parse.c"
break;
case 376:
#line 3164 "parse.y"
	{
			if (yystack.l_mark[0].v.number < -INT_MAX || yystack.l_mark[0].v.number > UINT_MAX) {
				yyerror("bad localpref %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			if (yystack.l_mark[0].v.number >= 0) {
				yyval.v.filter_set->type = ACTION_SET_LOCALPREF;
				yyval.v.filter_set->action.metric = yystack.l_mark[0].v.number;
			} else {
				yyval.v.filter_set->type = ACTION_SET_RELATIVE_LOCALPREF;
				yyval.v.filter_set->action.relative = yystack.l_mark[0].v.number;
			}
		}
#line 9103 "parse.c"
break;
case 377:
#line 3179 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT_MAX) {
				yyerror("bad localpref +%lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_RELATIVE_LOCALPREF;
			yyval.v.filter_set->action.relative = yystack.l_mark[0].v.number;
		}
#line 9117 "parse.c"
break;
case 378:
#line 3189 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT_MAX) {
				yyerror("bad localpref -%lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_RELATIVE_LOCALPREF;
			yyval.v.filter_set->action.relative = -yystack.l_mark[0].v.number;
		}
#line 9131 "parse.c"
break;
case 379:
#line 3199 "parse.y"
	{
			if (yystack.l_mark[0].v.number < -INT_MAX || yystack.l_mark[0].v.number > UINT_MAX) {
				yyerror("bad metric %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			if (yystack.l_mark[0].v.number >= 0) {
				yyval.v.filter_set->type = ACTION_SET_MED;
				yyval.v.filter_set->action.metric = yystack.l_mark[0].v.number;
			} else {
				yyval.v.filter_set->type = ACTION_SET_RELATIVE_MED;
				yyval.v.filter_set->action.relative = yystack.l_mark[0].v.number;
			}
		}
#line 9150 "parse.c"
break;
case 380:
#line 3214 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT_MAX) {
				yyerror("bad metric +%lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_RELATIVE_MED;
			yyval.v.filter_set->action.relative = yystack.l_mark[0].v.number;
		}
#line 9164 "parse.c"
break;
case 381:
#line 3224 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT_MAX) {
				yyerror("bad metric -%lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_RELATIVE_MED;
			yyval.v.filter_set->action.relative = -yystack.l_mark[0].v.number;
		}
#line 9178 "parse.c"
break;
case 382:
#line 3234 "parse.y"
	{	/* alias for MED */
			if (yystack.l_mark[0].v.number < -INT_MAX || yystack.l_mark[0].v.number > UINT_MAX) {
				yyerror("bad metric %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			if (yystack.l_mark[0].v.number >= 0) {
				yyval.v.filter_set->type = ACTION_SET_MED;
				yyval.v.filter_set->action.metric = yystack.l_mark[0].v.number;
			} else {
				yyval.v.filter_set->type = ACTION_SET_RELATIVE_MED;
				yyval.v.filter_set->action.relative = yystack.l_mark[0].v.number;
			}
		}
#line 9197 "parse.c"
break;
case 383:
#line 3249 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT_MAX) {
				yyerror("bad metric +%lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_RELATIVE_MED;
			yyval.v.filter_set->action.metric = yystack.l_mark[0].v.number;
		}
#line 9211 "parse.c"
break;
case 384:
#line 3259 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT_MAX) {
				yyerror("bad metric -%lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_RELATIVE_MED;
			yyval.v.filter_set->action.relative = -yystack.l_mark[0].v.number;
		}
#line 9225 "parse.c"
break;
case 385:
#line 3269 "parse.y"
	{
			if (yystack.l_mark[0].v.number < -INT_MAX || yystack.l_mark[0].v.number > UINT_MAX) {
				yyerror("bad weight %lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			if (yystack.l_mark[0].v.number > 0) {
				yyval.v.filter_set->type = ACTION_SET_WEIGHT;
				yyval.v.filter_set->action.metric = yystack.l_mark[0].v.number;
			} else {
				yyval.v.filter_set->type = ACTION_SET_RELATIVE_WEIGHT;
				yyval.v.filter_set->action.relative = yystack.l_mark[0].v.number;
			}
		}
#line 9244 "parse.c"
break;
case 386:
#line 3284 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT_MAX) {
				yyerror("bad weight +%lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_RELATIVE_WEIGHT;
			yyval.v.filter_set->action.relative = yystack.l_mark[0].v.number;
		}
#line 9258 "parse.c"
break;
case 387:
#line 3294 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > INT_MAX) {
				yyerror("bad weight -%lld", yystack.l_mark[0].v.number);
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_RELATIVE_WEIGHT;
			yyval.v.filter_set->action.relative = -yystack.l_mark[0].v.number;
		}
#line 9272 "parse.c"
break;
case 388:
#line 3304 "parse.y"
	{
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_NEXTHOP;
			memcpy(&yyval.v.filter_set->action.nexthop, &yystack.l_mark[0].v.addr,
			    sizeof(yyval.v.filter_set->action.nexthop));
		}
#line 9283 "parse.c"
break;
case 389:
#line 3311 "parse.y"
	{
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_NEXTHOP_BLACKHOLE;
		}
#line 9292 "parse.c"
break;
case 390:
#line 3316 "parse.y"
	{
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_NEXTHOP_REJECT;
		}
#line 9301 "parse.c"
break;
case 391:
#line 3321 "parse.y"
	{
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_NEXTHOP_NOMODIFY;
		}
#line 9310 "parse.c"
break;
case 392:
#line 3326 "parse.y"
	{
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_NEXTHOP_SELF;
		}
#line 9319 "parse.c"
break;
case 393:
#line 3331 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > 128) {
				yyerror("bad number of prepends");
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_PREPEND_SELF;
			yyval.v.filter_set->action.prepend = yystack.l_mark[0].v.number;
		}
#line 9333 "parse.c"
break;
case 394:
#line 3341 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 0 || yystack.l_mark[0].v.number > 128) {
				yyerror("bad number of prepends");
				YYERROR;
			}
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_PREPEND_PEER;
			yyval.v.filter_set->action.prepend = yystack.l_mark[0].v.number;
		}
#line 9347 "parse.c"
break;
case 395:
#line 3351 "parse.y"
	{
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_AS_OVERRIDE;
		}
#line 9356 "parse.c"
break;
case 396:
#line 3356 "parse.y"
	{
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_PFTABLE;
			if (!(cmd_opts & BGPD_OPT_NOACTION) &&
			    pftable_exists(yystack.l_mark[0].v.string) != 0) {
				yyerror("pftable name does not exist");
				free(yystack.l_mark[0].v.string);
				free(yyval.v.filter_set);
				YYERROR;
			}
			if (strlcpy(yyval.v.filter_set->action.pftable, yystack.l_mark[0].v.string,
			    sizeof(yyval.v.filter_set->action.pftable)) >=
			    sizeof(yyval.v.filter_set->action.pftable)) {
				yyerror("pftable name too long");
				free(yystack.l_mark[0].v.string);
				free(yyval.v.filter_set);
				YYERROR;
			}
			if (pftable_add(yystack.l_mark[0].v.string) != 0) {
				yyerror("Couldn't register table");
				free(yystack.l_mark[0].v.string);
				free(yyval.v.filter_set);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 9387 "parse.c"
break;
case 397:
#line 3383 "parse.y"
	{
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_RTLABEL;
			if (strlcpy(yyval.v.filter_set->action.rtlabel, yystack.l_mark[0].v.string,
			    sizeof(yyval.v.filter_set->action.rtlabel)) >=
			    sizeof(yyval.v.filter_set->action.rtlabel)) {
				yyerror("rtlabel name too long");
				free(yystack.l_mark[0].v.string);
				free(yyval.v.filter_set);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 9405 "parse.c"
break;
case 398:
#line 3397 "parse.y"
	{
			uint8_t f1, f2, f3;

			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			if (yystack.l_mark[-1].v.u8)
				yyval.v.filter_set->type = ACTION_DEL_COMMUNITY;
			else
				yyval.v.filter_set->type = ACTION_SET_COMMUNITY;

			if (parsecommunity(&yyval.v.filter_set->action.community, yystack.l_mark[-2].v.u8, yystack.l_mark[0].v.string) ==
			    -1) {
				free(yystack.l_mark[0].v.string);
				free(yyval.v.filter_set);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
			/* Don't allow setting of any match */
			f1 = yyval.v.filter_set->action.community.flags >> 8;
			f2 = yyval.v.filter_set->action.community.flags >> 16;
			f3 = yyval.v.filter_set->action.community.flags >> 24;
			if (!yystack.l_mark[-1].v.u8 && (f1 == COMMUNITY_ANY ||
			    f2 == COMMUNITY_ANY || f3 == COMMUNITY_ANY)) {
				yyerror("'*' is not allowed in set community");
				free(yyval.v.filter_set);
				YYERROR;
			}
		}
#line 9437 "parse.c"
break;
case 399:
#line 3425 "parse.y"
	{
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			if (yystack.l_mark[-2].v.u8)
				yyval.v.filter_set->type = ACTION_DEL_COMMUNITY;
			else
				yyval.v.filter_set->type = ACTION_SET_COMMUNITY;

			if (parseextcommunity(&yyval.v.filter_set->action.community,
			    yystack.l_mark[-1].v.string, yystack.l_mark[0].v.string) == -1) {
				free(yystack.l_mark[-1].v.string);
				free(yystack.l_mark[0].v.string);
				free(yyval.v.filter_set);
				YYERROR;
			}
			free(yystack.l_mark[-1].v.string);
			free(yystack.l_mark[0].v.string);
		}
#line 9459 "parse.c"
break;
case 400:
#line 3443 "parse.y"
	{
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			if (yystack.l_mark[-2].v.u8)
				yyval.v.filter_set->type = ACTION_DEL_COMMUNITY;
			else
				yyval.v.filter_set->type = ACTION_SET_COMMUNITY;

			if (parseextcommunity(&yyval.v.filter_set->action.community,
			    "ovs", yystack.l_mark[0].v.string) == -1) {
				free(yystack.l_mark[0].v.string);
				free(yyval.v.filter_set);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 9479 "parse.c"
break;
case 401:
#line 3459 "parse.y"
	{
			if ((yyval.v.filter_set = calloc(1, sizeof(struct filter_set))) == NULL)
				fatal(NULL);
			yyval.v.filter_set->type = ACTION_SET_ORIGIN;
			yyval.v.filter_set->action.origin = yystack.l_mark[0].v.number;
		}
#line 9489 "parse.c"
break;
case 402:
#line 3467 "parse.y"
	{
			if (!strcmp(yystack.l_mark[0].v.string, "egp"))
				yyval.v.number = ORIGIN_EGP;
			else if (!strcmp(yystack.l_mark[0].v.string, "igp"))
				yyval.v.number = ORIGIN_IGP;
			else if (!strcmp(yystack.l_mark[0].v.string, "incomplete"))
				yyval.v.number = ORIGIN_INCOMPLETE;
			else {
				yyerror("unknown origin \"%s\"", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 9507 "parse.c"
break;
case 403:
#line 3482 "parse.y"
	{
			if (!strcmp(yystack.l_mark[0].v.string, "not-found"))
				yyval.v.number = ROA_NOTFOUND;
			else if (!strcmp(yystack.l_mark[0].v.string, "invalid"))
				yyval.v.number = ROA_INVALID;
			else if (!strcmp(yystack.l_mark[0].v.string, "valid"))
				yyval.v.number = ROA_VALID;
			else {
				yyerror("unknown roa validity \"%s\"", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 9525 "parse.c"
break;
case 404:
#line 3497 "parse.y"
	{
			yyval.v.priority.set = 0;
			yyval.v.priority.val = 0;
		}
#line 9533 "parse.c"
break;
case 405:
#line 3501 "parse.y"
	{
			if (yystack.l_mark[0].v.number < 1 || yystack.l_mark[0].v.number > 255) {
				yyerror("priority must be between 1 and 255");
				YYERROR;
			}
			yyval.v.priority.set = 1;
			yyval.v.priority.val = yystack.l_mark[0].v.number;
		}
#line 9545 "parse.c"
break;
case 406:
#line 3511 "parse.y"
	{
			if (!strcmp(yystack.l_mark[0].v.string, "unknown"))
				yyval.v.number = ASPA_UNKNOWN;
			else if (!strcmp(yystack.l_mark[0].v.string, "invalid"))
				yyval.v.number = ASPA_INVALID;
			else if (!strcmp(yystack.l_mark[0].v.string, "valid"))
				yyval.v.number = ASPA_VALID;
			else {
				yyerror("unknown aspa validity \"%s\"", yystack.l_mark[0].v.string);
				free(yystack.l_mark[0].v.string);
				YYERROR;
			}
			free(yystack.l_mark[0].v.string);
		}
#line 9563 "parse.c"
break;
case 413:
#line 3536 "parse.y"
	{ yyval.v.u8 = OP_EQ; }
#line 9568 "parse.c"
break;
case 414:
#line 3537 "parse.y"
	{ yyval.v.u8 = OP_NE; }
#line 9573 "parse.c"
break;
case 415:
#line 3538 "parse.y"
	{ yyval.v.u8 = OP_LE; }
#line 9578 "parse.c"
break;
case 416:
#line 3539 "parse.y"
	{ yyval.v.u8 = OP_LT; }
#line 9583 "parse.c"
break;
case 417:
#line 3540 "parse.y"
	{ yyval.v.u8 = OP_GE; }
#line 9588 "parse.c"
break;
case 418:
#line 3541 "parse.y"
	{ yyval.v.u8 = OP_GT; }
#line 9593 "parse.c"
break;
case 419:
#line 3544 "parse.y"
	{ yyval.v.u8 = OP_EQ; }
#line 9598 "parse.c"
break;
case 420:
#line 3545 "parse.y"
	{ yyval.v.u8 = OP_NE; }
#line 9603 "parse.c"
break;
case 421:
#line 3548 "parse.y"
	{ yyval.v.u8 = OP_RANGE; }
#line 9608 "parse.c"
break;
case 422:
#line 3549 "parse.y"
	{ yyval.v.u8 = OP_XRANGE; }
#line 9613 "parse.c"
break;
#line 9615 "parse.c"
    default:
        break;
    }
    yystack.s_mark -= yym;
    yystate = *yystack.s_mark;
    yystack.l_mark -= yym;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    yystack.p_mark -= yym;
#endif
    yym = yylhs[yyn];
    if (yystate == 0 && yym == 0)
    {
#if YYDEBUG
        if (yydebug)
        {
            fprintf(stderr, "%s[%d]: after reduction, ", YYDEBUGSTR, yydepth);
#ifdef YYSTYPE_TOSTRING
#if YYBTYACC
            if (!yytrial)
#endif /* YYBTYACC */
                fprintf(stderr, "result is <%s>, ", YYSTYPE_TOSTRING(yystos[YYFINAL], yyval));
#endif
            fprintf(stderr, "shifting from state 0 to final state %d\n", YYFINAL);
        }
#endif
        yystate = YYFINAL;
        *++yystack.s_mark = YYFINAL;
        *++yystack.l_mark = yyval;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        *++yystack.p_mark = yyloc;
#endif
        if (yychar < 0)
        {
#if YYBTYACC
            do {
            if (yylvp < yylve)
            {
                /* we're currently re-reading tokens */
                yylval = *yylvp++;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                yylloc = *yylpp++;
#endif
                yychar = *yylexp++;
                break;
            }
            if (yyps->save)
            {
                /* in trial mode; save scanner results for future parse attempts */
                if (yylvp == yylvlim)
                {   /* Enlarge lexical value queue */
                    size_t p = (size_t) (yylvp - yylvals);
                    size_t s = (size_t) (yylvlim - yylvals);

                    s += YYLVQUEUEGROWTH;
                    if ((yylexemes = (YYINT *)realloc(yylexemes, s * sizeof(YYINT))) == NULL)
                        goto yyenomem;
                    if ((yylvals   = (YYSTYPE *)realloc(yylvals, s * sizeof(YYSTYPE))) == NULL)
                        goto yyenomem;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                    if ((yylpsns   = (YYLTYPE *)realloc(yylpsns, s * sizeof(YYLTYPE))) == NULL)
                        goto yyenomem;
#endif
                    yylvp   = yylve = yylvals + p;
                    yylvlim = yylvals + s;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                    yylpp   = yylpe = yylpsns + p;
                    yylplim = yylpsns + s;
#endif
                    yylexp  = yylexemes + p;
                }
                *yylexp = (YYINT) YYLEX;
                *yylvp++ = yylval;
                yylve++;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
                *yylpp++ = yylloc;
                yylpe++;
#endif
                yychar = *yylexp++;
                break;
            }
            /* normal operation, no conflict encountered */
#endif /* YYBTYACC */
            yychar = YYLEX;
#if YYBTYACC
            } while (0);
#endif /* YYBTYACC */
            if (yychar < 0) yychar = YYEOF;
#if YYDEBUG
            if (yydebug)
            {
                if ((yys = yyname[YYTRANSLATE(yychar)]) == NULL) yys = yyname[YYUNDFTOKEN];
                fprintf(stderr, "%s[%d]: state %d, reading token %d (%s)\n",
                                YYDEBUGSTR, yydepth, YYFINAL, yychar, yys);
            }
#endif
        }
        if (yychar == YYEOF) goto yyaccept;
        goto yyloop;
    }
    if (((yyn = yygindex[yym]) != 0) && (yyn += yystate) >= 0 &&
            yyn <= YYTABLESIZE && yycheck[yyn] == (YYINT) yystate)
        yystate = yytable[yyn];
    else
        yystate = yydgoto[yym];
#if YYDEBUG
    if (yydebug)
    {
        fprintf(stderr, "%s[%d]: after reduction, ", YYDEBUGSTR, yydepth);
#ifdef YYSTYPE_TOSTRING
#if YYBTYACC
        if (!yytrial)
#endif /* YYBTYACC */
            fprintf(stderr, "result is <%s>, ", YYSTYPE_TOSTRING(yystos[yystate], yyval));
#endif
        fprintf(stderr, "shifting from state %d to state %d\n", *yystack.s_mark, yystate);
    }
#endif
    if (yystack.s_mark >= yystack.s_last && yygrowstack(&yystack) == YYENOMEM) goto yyoverflow;
    *++yystack.s_mark = (YYINT) yystate;
    *++yystack.l_mark = yyval;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    *++yystack.p_mark = yyloc;
#endif
    goto yyloop;
#if YYBTYACC

    /* Reduction declares that this path is valid. Set yypath and do a full parse */
yyvalid:
    if (yypath) YYABORT;
    while (yyps->save)
    {
        YYParseState *save = yyps->save;
        yyps->save = save->save;
        save->save = yypath;
        yypath = save;
    }
#if YYDEBUG
    if (yydebug)
        fprintf(stderr, "%s[%d]: state %d, CONFLICT trial successful, backtracking to state %d, %d tokens\n",
                        YYDEBUGSTR, yydepth, yystate, yypath->state, (int)(yylvp - yylvals - yypath->lexeme));
#endif
    if (yyerrctx)
    {
        yyFreeState(yyerrctx);
        yyerrctx = NULL;
    }
    yylvp          = yylvals + yypath->lexeme;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    yylpp          = yylpsns + yypath->lexeme;
#endif
    yylexp         = yylexemes + yypath->lexeme;
    yychar         = YYEMPTY;
    yystack.s_mark = yystack.s_base + (yypath->yystack.s_mark - yypath->yystack.s_base);
    memcpy (yystack.s_base, yypath->yystack.s_base, (size_t) (yystack.s_mark - yystack.s_base + 1) * sizeof(YYINT));
    yystack.l_mark = yystack.l_base + (yypath->yystack.l_mark - yypath->yystack.l_base);
    memcpy (yystack.l_base, yypath->yystack.l_base, (size_t) (yystack.l_mark - yystack.l_base + 1) * sizeof(YYSTYPE));
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
    yystack.p_mark = yystack.p_base + (yypath->yystack.p_mark - yypath->yystack.p_base);
    memcpy (yystack.p_base, yypath->yystack.p_base, (size_t) (yystack.p_mark - yystack.p_base + 1) * sizeof(YYLTYPE));
#endif
    yystate        = yypath->state;
    goto yyloop;
#endif /* YYBTYACC */

yyoverflow:
    YYERROR_CALL("yacc stack overflow");
#if YYBTYACC
    goto yyabort_nomem;
yyenomem:
    YYERROR_CALL("memory exhausted");
yyabort_nomem:
#endif /* YYBTYACC */
    yyresult = 2;
    goto yyreturn;

yyabort:
    yyresult = 1;
    goto yyreturn;

yyaccept:
#if YYBTYACC
    if (yyps->save) goto yyvalid;
#endif /* YYBTYACC */
    yyresult = 0;

yyreturn:
#if defined(YYDESTRUCT_CALL)
    if (yychar != YYEOF && yychar != YYEMPTY)
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        YYDESTRUCT_CALL("cleanup: discarding token", yychar, &yylval, &yylloc);
#else
        YYDESTRUCT_CALL("cleanup: discarding token", yychar, &yylval);
#endif /* defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED) */

    {
        YYSTYPE *pv;
#if defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED)
        YYLTYPE *pp;

        for (pv = yystack.l_base, pp = yystack.p_base; pv <= yystack.l_mark; ++pv, ++pp)
             YYDESTRUCT_CALL("cleanup: discarding state",
                             yystos[*(yystack.s_base + (pv - yystack.l_base))], pv, pp);
#else
        for (pv = yystack.l_base; pv <= yystack.l_mark; ++pv)
             YYDESTRUCT_CALL("cleanup: discarding state",
                             yystos[*(yystack.s_base + (pv - yystack.l_base))], pv);
#endif /* defined(YYLTYPE) || defined(YYLTYPE_IS_DECLARED) */
    }
#endif /* defined(YYDESTRUCT_CALL) */

#if YYBTYACC
    if (yyerrctx)
    {
        yyFreeState(yyerrctx);
        yyerrctx = NULL;
    }
    while (yyps)
    {
        YYParseState *save = yyps;
        yyps = save->save;
        save->save = NULL;
        yyFreeState(save);
    }
    while (yypath)
    {
        YYParseState *save = yypath;
        yypath = save->save;
        save->save = NULL;
        yyFreeState(save);
    }
#endif /* YYBTYACC */
    yyfreestack(&yystack);
    return (yyresult);
}

#ifndef _KR3DM_MAIN_H
#define _KR3DM_MAIN_H

#define TIMER_ON    1
#define TIMER_OFF   0

typedef struct
{
    struct timer_list*  polling_timer ;
    unsigned long       polling_time ;
    unsigned int        current_timer_state ;
    unsigned int        saved_timer_state ;
} KR3DM_timer_t ;

typedef struct
{
    short X_acc ;
    short Y_acc ;
    short Z_acc ;
} KR3DM_acc_t ;

#define KR3DM_ON		0
#define KR3DM_THREAD		1
#define KR3DM_NEWDATA		2
typedef struct
{
    struct list_head list;
    volatile unsigned long status;
} KR3DM_status_t;

extern KR3DM_timer_t KR3DM_timer ;
extern KR3DM_status_t KR3DM_status ;

extern int KR3DM_operation_mode;

extern void (*KR3DM_report_func)( KR3DM_acc_t* ) ; 

extern void KR3DM_timer_timeout( unsigned long ) ;

extern int  KR3DM_timer_init( void ) ;
extern int  KR3DM_timer_exit( void ) ;

extern int  KR3DM_timer_enable( unsigned long ) ;
extern int  KR3DM_timer_disable( void ) ;

extern unsigned long KR3DM_timer_get_polling_time( void ) ;
extern void KR3DM_timer_set_polling_time( unsigned long ) ;

extern void KR3DM_report_sensorhal( KR3DM_acc_t* ) ;
extern void KR3DM_report_akmd2( KR3DM_acc_t* ) ;
extern void KR3DM_report_sensorhal_akmd2( KR3DM_acc_t* ) ;
extern void KR3DM_calibrate(void);

#endif


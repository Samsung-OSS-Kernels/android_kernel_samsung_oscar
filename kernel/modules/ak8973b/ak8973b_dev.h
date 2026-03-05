
#ifndef _AK_DEV_H
#define _AK_DEV_H


extern void    AKECS_Reset( void ) ;
extern int     AKECS_SetMeasure( void ) ;
extern int     AKECS_SetE2PRead( void ) ;
extern int     AKECS_PowerDown( void ) ;
extern int     AKECS_GetEEPROMData( void ) ;
extern int     AKECS_SetMode( char ) ;
extern int     AKECS_TransRBuff( char*, int ) ;
extern int     AKECS_GetData( short* ) ;
extern void    AKECS_DATA_Measure( void ) ;
extern void    AKECS_Report_Value( short* ) ;

#endif


#ifndef _AK_DEV_H
#define _AK_DEV_H


void    AKECS_Reset( void ) ;
 int     AKECS_SetMeasure( void ) ;
 int     AKECS_SetE2PRead( void ) ;
 int     AKECS_PowerDown( void ) ;
 int     AKECS_GetEEPROMData( void ) ;
 int     AKECS_SetMode( char ) ;
 int     AKECS_TransRBuff( char, int ) ;
 int     AKECS_GetData( short ) ;
void     AKECS_DATA_Measure( void ) ;
 void    AKECS_Report_Value( short* ) ;

#endif

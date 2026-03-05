#ifndef _BMA023_COMMON_H_
#define _BMA023_COMMON_H_


#if 0
#define error(fmt,arg...) printk( KERN_CRIT "BMA023 error: " fmt "\n", ## arg)
#define debug(fmt,arg...) printk( KERN_CRIT "BMA023 debug: " fmt "\n", ## arg)
#define trace_in()  debug( "%s +", __FUNCTION__ )
#define trace_out()  debug( "%s -", __FUNCTION__ )
#else
#define error(fmt,arg...) 
#define debug(fmt,arg...) 
#define trace_in()  
#define trace_out() 
#endif

#endif 

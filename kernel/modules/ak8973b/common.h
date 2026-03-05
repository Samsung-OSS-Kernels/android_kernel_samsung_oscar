#ifndef _AK_COMMON_H_
#define _AK_COMMON_H_

#if 0
    #define gprintk(fmt, x... ) printk("%s(%d): "fmt,__FUNCTION__,__LINE__,## x)
    #define error(fmt,arg...) printk( KERN_CRIT "AK8973b error: " fmt "\n", ## arg)
    #define debug(fmt,arg...) printk( KERN_CRIT "AK8973b debug: " fmt "\n", ## arg)
    #define trace_in()  debug( "%s +", __FUNCTION__ )
    #define trace_out()  debug( "%s -", __FUNCTION__ )
#else
    #define gprintk(x...)
    #define error(fmt,arg...) 
    #define debug(fmt,arg...) 
    #define trace_in()  
    #define trace_out() 
#endif

#endif 

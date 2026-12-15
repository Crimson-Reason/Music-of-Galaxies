/* FScriptFunctions.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  
 
#import <Foundation/Foundation.h>

extern NSString *FSExecutionErrorException; 
extern NSString *FSUserAbortedException; 

void volatile FSVerifClassArgs(NSString *methodName, int nbArgrs, ...);       
void volatile FSVerifClassArgsNoNil(NSString *methodName, int nbArgrs, ...);  

void volatile FSArgumentError(id argument, int index, NSString *expectedClass, NSString *methodName) __attribute__ ((noreturn)); 

void  FSExecError(NSString *errorStr) __attribute__ ((noreturn));

void volatile FSUserAborted() __attribute__ ((noreturn));

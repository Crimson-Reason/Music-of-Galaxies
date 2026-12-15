/* FScript.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  

// This file import all F-Script public headers you need 
// in order to work with the F-Script framework

#import <FScript/build_config.h> 

#ifdef BUILD_WITH_APPKIT
#import <FScript/FSInterpreterView.h>
#endif

#import <FScript/Array.h>
#import <FScript/Block.h>
#import <FScript/FSBoolean.h>
#import <FScript/FSInterpreter.h>
#import <FScript/FSInterpreterResult.h>
#import <FScript/FSNSObject.h>
#import <FScript/FSVoid.h>
#import <FScript/Number.h>
#import <FScript/FSPoint.h>
#import <FScript/Rectangle.h>
#import <FScript/FSNSString.h>
#import <FScript/FSNSMutableString.h>
#import <FScript/System.h>
#import <FScript/FSNSProxy.h> 
#import <FScript/FSNSArray.h>
#import <FScript/FSNSDate.h>
#import <FScript/FSNSNumber.h>
#import <FScript/FScriptFunctions.h>
#import <FScript/FSSize.h>
#import <FScript/Range.h>

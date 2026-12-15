/* FSNSProxy.h Copyright (c) 1998-2001 Philippe Mougin.  */
/* This software is open source. See the license.  */  


#import "FSNSObject.h"
#import <Foundation/NSProxy.h>

@class Block;


@interface NSProxy(FSNSProxy)

///////////////// USER METHODS //////////////

+ (id)classOrMetaclass;
+ (FSBoolean *)operator_equal_equal:(id)operand2;
+ (FSBoolean *)operator_tilde_tilde:(id)operand2;
+ (NSString *)printString;

-(id)classOrMetaclass;  


@end

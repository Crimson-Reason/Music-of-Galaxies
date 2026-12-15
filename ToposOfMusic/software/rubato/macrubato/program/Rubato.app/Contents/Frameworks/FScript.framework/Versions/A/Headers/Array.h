/*   Array.h Copyright (c) 1998-2001 Philippe Mougin.     */
/*   This software is open source. See the license.   */


#import <Foundation/Foundation.h>
#import "FSNSObject.h"

@class NSTableView ;
@class Block;
@class Number;

 
@interface Array: NSMutableArray
{
 unsigned retainCount;
 char type;
 id rep;  // internal representation
} 


///////////////////////////////////// USER METHODS

+ (int) format;
+ (void) setFormat:(int)theFormat;

- (void)add:(id)elem;
- (id)at:(id)index;
- (id)at:(id)index put:(id)elem;
- (Array *)clone;
- (Array *)difference:(Array *)operand2;
- (Array *)distinct;
- (Array *)distinctId;
- (Array *)dup;
- (Array *)index;
- (void)insert:(id)obj at:(Number *)index;
- (void) inspectWith:(Array *)blocks;
- (Array *)intersection:(Array *)operand2;
- (Array *)minus:(Array *)operand2; // deprecated
- (id)operator_backslash:(Block*)operand2;
- (Array *)operator_backslash_backslash:(Block*)operand2;
- (id)operator_equal:(id)operand2;
- (Number *)operator_exclam:(id)anObject;
- (Number *)operator_exclam_exclam:(id)anObject;
- (Array *)operator_greater_less:(id)operand2;
- (Array *)operator_plus_plus:(Array *)operand2;
- (id)operator_tilde_equal:(id)operand2;
- (Array *)prefix;
- (void)removeAt:(Number *)index;
- (Array *)replication:(Array *)operand2;
- (id)reverse;
- (Array *)rotation:(Number *)operand2;  
- (void)setValue:(id)operand2;
- (Number *)size;
- (Array *)sort;
- (Array *)subpartsOfSize:(Number *)size;
- (Array *)transposition:(Array *)operand2;
- (Array *)union:(Array *)operand2;

///////////////////////////////////// OTHER METHOD

+ (void)initialize;
+ (double) maxCount;

- (void)addObject:(id)anObject;
- copyWithZone:(NSZone *)zone;
- (unsigned)count;
- (void)dealloc;
- (NSString *)description;
- (NSString *)descriptionLimited:(unsigned)nbElem;
- init;
- initFrom:(double)from to:(double)to step:(double)step;
- initFilledWith:(id)elem count:(unsigned)nb;
- initWithCapacity:(unsigned)aNumItems;  // designated initializer
- initWithObjects:(id *)objects count:(unsigned)nb;
- (void)insertObject:anObject atIndex:(unsigned)index;
- mutableCopyWithZone:(NSZone *)zone;
- objectAtIndex:(unsigned)index;
- (void)removeLastObject;
- (void)removeObjectAtIndex:(unsigned)index;
- (void)replaceObjectAtIndex:(unsigned int)index withObject:(id)anObject;
- (void)setValue:(Array *)val;
- (NSArray *)subarrayWithRange:(NSRange)range;

@end

/*   Block.h Copyright (c) 1998-2001 Philippe Mougin.         */
/*   This software is open source. See the license.       */

#import "FSNSObject.h"

@class BlockInspector;
@class BlockRep;
@class SymbolTable;
@class CompiledCodeNode;
@class FSInterpreter;

@interface Block:NSObject <NSCopying , NSCoding>
{
  union u_Block
  {
    Block *next;
    BlockRep *blockRep;
  } rep;
  BlockInspector *inspector;
  unsigned retainCount;    
}

+ allocWithZone:(NSZone *)zone;
+ blockWithSelector:(SEL)theSelector;
+ blockWithSource:(NSString *)source parentSymbolTable:(SymbolTable *)parentSymbolTable;  // May raise
+ blockWithSource:(NSString *)source parentSymbolTable:(SymbolTable *)parentSymbolTable onError:(Block *)errorBlock; // May raise
+ (void)initialize;

- (void) compilIfNeeded; // May raise
- (id) compilOnError:(Block *)errorBlock; // May raise
- copy;
- copyWithZone:(NSZone *)zone;
- (void)dealloc;
- (void)encodeWithCoder:(NSCoder *)aCoder;
- (unsigned) hash;
- (id) initWithBlockRep:(BlockRep *)theBlockRep;
- (id)initWithCoder:(NSCoder *)aDecoder;
- initWithCode:(CompiledCodeNode *)theCode symbolTable:(SymbolTable*)theSymbolTable signature:(struct BlockSignature)theSignature source:(NSString*)theSource isCompiled:(BOOL)is_comp isCompact:(BOOL)isCompactArg sel:(SEL)theSel selStr:(NSString*)theSelStr;
   // This method retains theCode, theSymbolTable and theSource. No copy.

- (BOOL) isEqual:anObject;

- (void) release;
- (id) retain;
- (unsigned int) retainCount;

- (void) setInterpreter:(FSInterpreter *)theInterpreter;

-(SymbolTable *) symbolTableLocale;

-(id) valueArgs:(id*)args count:(unsigned)count;

///////////////////////////////// USER METHODS ////////////////////////

- (int)argumentCount;
- (void) bind:(NSString *)name to:(id)anObject;
- (id) binding:(NSString*)name;
- (Block*) clone;
- (Block*) dup;
- (void) inspect;
- (void) return;
- (void) return:(id)rv;
- (void)setValue:(id)operand2;
- (id) value;
- (id) value:(id)arg1;
- (id) value:(id)arg1 value:(id)arg2;
- (id) value:(id)arg1 value:(id)arg2 value:(id)arg3;
- (id) value:(id)arg1 value:(id)arg2 value:(id)arg3 value:(id)arg4;
- (id) value:(id)arg1 value:(id)arg2 value:(id)arg3 value:(id)arg4 value:(id)arg5;
- (id) value:(id)arg1 value:(id)arg2 value:(id)arg3 value:(id)arg4 value:(id)arg5 value:(id)arg6;
- (id) value:(id)arg1 value:(id)arg2 value:(id)arg3 value:(id)arg4 value:(id)arg5 value:(id)arg6 value:(id)arg7;
- (id) value:(id)arg1 value:(id)arg2 value:(id)arg3 value:(id)arg4 value:(id)arg5 value:(id)arg6 value:(id)arg7 value:(id)arg8;
- (id) value:(id)arg1 value:(id)arg2 value:(id)arg3 value:(id)arg4 value:(id)arg5 value:(id)arg6 value:(id)arg7 value:(id)arg8 value:(id)arg9;
- (id) value:(id)arg1 value:(id)arg2 value:(id)arg3 value:(id)arg4 value:(id)arg5 value:(id)arg6 value:(id)arg7 value:(id)arg8 value:(id)arg9 value:(id)arg10;
- (id) valueWithArguments:(Array*)operand2;
- (void) whileFalse;
- (void) whileFalse:(Block*)iterationBlock;
- (void) whileTrue;
- (void) whileTrue:(Block*)iterationBlock;

@end

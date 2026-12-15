/* FSInterpreter.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  

#import <Foundation/Foundation.h>
#import "FSInterpreterResult.h"

@class Executor;

@interface FSInterpreter : NSObject <NSCoding>
{
  Executor *executor;
}

- (NSArray *) allDefinedSymbols; // deprecated
- (NSArray *) identifiers;
- (FSInterpreterResult *) execute:(NSString *)command;
- (void) installTutorial;
- (id)   objectForSymbol:(NSString *)symbol found:(BOOL *)found; // found may be passed as NULL. Note: this method is deprecated
- (id)   objectForIdentifier:(NSString *)identifier found:(BOOL *)found; // found may be passed as NULL
- (void) setObject:(id)object forSymbol:(NSString *)symbol; // Note: this method is deprecated
- (void) setObject:(id)object forIdentifier:(NSString *)identifier;
- (BOOL) setJournalName:(NSString *)filename;
- (void) setShouldJournal:(BOOL)shouldJournal;
- (BOOL) shouldJournal;

@end

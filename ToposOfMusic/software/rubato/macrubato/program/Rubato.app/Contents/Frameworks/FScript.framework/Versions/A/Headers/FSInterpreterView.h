/* FSInterpreterView.h Copyright (c) 1998-2001 Philippe Mougin.  */
/*   This software is open source. See the license.  */  

#import <AppKit/AppKit.h>

@class FSInterpreter;

@interface FSInterpreterView : NSView
{
  FSInterpreter *interpreter;
} 

- (float)fontSize;
- (FSInterpreter *)interpreter;
- (void)newBigBrowser:sender;
- (void)newKVBrowser:sender;
- (void)notifyUser:(NSString *)message;
- (void)putCommand:(NSString *)command;
- (void)setFontSize:(int)theSize;

@end

#include "open_target_picker.h"

#import <AppKit/AppKit.h>

#include <QString>

QString OpenTargetPicker::pick() {
  NSOpenPanel *panel = [NSOpenPanel openPanel];
  [panel setCanChooseFiles:YES];
  [panel setCanChooseDirectories:YES];
  [panel setAllowsMultipleSelection:NO];
  [panel setResolvesAliases:YES];
  [panel setCanCreateDirectories:NO];
  [panel setTitle:@"打开"];
  [panel setPrompt:@"打开"];

  const NSModalResponse response = [panel runModal];
  if (response != NSModalResponseOK) {
    return {};
  }

  NSArray<NSURL *> *urls = [panel URLs];
  if (urls == nil || [urls count] == 0) {
    return {};
  }

  NSURL *url = [urls objectAtIndex:0];
  NSString *path = [url path];
  if (path == nil) {
    return {};
  }
  return QString::fromNSString(path);
}

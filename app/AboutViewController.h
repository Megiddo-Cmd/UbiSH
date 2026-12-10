//
//  AboutViewController.h
//  iSH
//
//  Created by Theodore Dubois on 9/23/18.
//

#import <UIKit/UIKit.h>
#import "Terminal.h"

NS_ASSUME_NONNULL_BEGIN

@interface AboutViewController : UITableViewController

@property BOOL includeDebugPanel;
@property BOOL recoveryMode;
@property (nullable, nonatomic) Terminal *terminal;

@end

NS_ASSUME_NONNULL_END

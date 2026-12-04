#import <UIKit/UIKit.h>
#include "../native/selftest.h"
@interface LabController : UIViewController
@property(nonatomic,strong) UITextView *log;
@end
@implementation LabController
- (void)viewDidLoad {
    [super viewDidLoad];
    self.title = @"ARM64 Lab";
    self.view.backgroundColor = UIColor.whiteColor;
    UILabel *header = [UILabel new];
    header.text = @"Native emulator self-test";
    header.font = [UIFont boldSystemFontOfSize:20];
    header.textColor = UIColor.blackColor;
    header.numberOfLines = 0;
    UIButton *run = [UIButton buttonWithType:UIButtonTypeSystem];
    [run setTitle:@"Run bundled ARM64 programs" forState:UIControlStateNormal];
    [run addTarget:self action:@selector(runTests) forControlEvents:UIControlEventTouchUpInside];
    self.log = [UITextView new];
    self.log.editable = NO;
    self.log.font = [UIFont fontWithName:@"Menlo-Regular" size:14];
    self.log.textColor = UIColor.blackColor;
    self.log.backgroundColor = UIColor.whiteColor;
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:@[header,run,self.log]];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = 12;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:stack];
    UILayoutGuide *guide = self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [stack.topAnchor constraintEqualToAnchor:guide.topAnchor constant:16],
        [stack.leadingAnchor constraintEqualToAnchor:guide.leadingAnchor constant:16],
        [stack.trailingAnchor constraintEqualToAnchor:guide.trailingAnchor constant:-16],
        [stack.bottomAnchor constraintEqualToAnchor:guide.bottomAnchor constant:-16],
        [run.heightAnchor constraintGreaterThanOrEqualToConstant:44]]];
    [self runTests];
}
- (void)runTests {
    NSMutableString *report = [NSMutableString stringWithFormat:@"Host iOS %@\nC interpreter • no JIT or WebView\nSynthetic fixtures only\n\n",UIDevice.currentDevice.systemVersion];
    NSArray<NSString *> *names = @[@"standalone",@"hello"];
    unsigned passed=0;
    for (unsigned i=0;i<names.count;i++) {
        NSString *name=names[i];
        NSString *path = [[NSBundle mainBundle] pathForResource:name ofType:@"macho"];
        NSData *bytes = path ? [NSData dataWithContentsOfFile:path] : nil;
        if (!bytes) { [report appendFormat:@"%@ — missing\n",name]; continue; }
        GuestResult result;
        BOOL ok = lab_check(bytes.bytes,bytes.length,i,&result);
        if(ok)passed++;
        NSString *out = [[NSString alloc] initWithBytes:result.output length:result.output_len encoding:NSUTF8StringEncoding];
        [report appendFormat:@"%@ — %@\nx0=%llu steps=%u services=%u exit=%d\n%@\n",name,ok?@"PASS":@"FAIL",(unsigned long long)result.x0,result.steps,result.calls,result.exit_code,out ?: @"(non-UTF8)"];
        if(result.error)[report appendFormat:@"Error: %s\n",result.error];
    }
    [report appendFormat:@"%u/2 host self-tests passed.\n",passed];
    self.log.text=report;
}
@end
@interface LabDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic,strong) UIWindow *window;
@end
@implementation LabDelegate
- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)launchOptions {
    self.window=[[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
    self.window.rootViewController=[[UINavigationController alloc] initWithRootViewController:[LabController new]];
    [self.window makeKeyAndVisible];
    return YES;
}
@end
int main(int argc,char **argv) { @autoreleasepool { return UIApplicationMain(argc,argv,nil,NSStringFromClass(LabDelegate.class)); } }

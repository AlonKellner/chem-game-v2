// (Stage 516, docs/TDD_516_QUIET_WINDOWS.md) Loaded into a Godot that a tool runs on the GPU (tools/quiet_godot.py): its
// window stands below the desktop's picture, where nothing shows it; the application is none a person can switch to (no
// Dock icon, no menu bar) and never comes to the front. The frames are the same: they are drawn to the host's own
// 1920 x 1080 viewport. The window is on the screen's list all the same, and not merely left out of it: macOS gives a
// window that is hidden, clear or wholly behind another application's a frame 120 times a second and no more, whatever
// vsync says, and a mark faster than that would be timed at 8.33 ms.
#import <AppKit/AppKit.h>
#import <objc/runtime.h>

static void put(Class of, SEL what, id block) {
	Method method = class_getInstanceMethod(of, what);
	if (method != NULL) {
		class_replaceMethod(of, what, imp_implementationWithBlock(block), method_getTypeEncoding(method));
	}
}

static id<NSObject> awake; // (kept: let go, the activity ends)

__attribute__((constructor)) static void quiet(void) {
	@autoreleasepool {
		unsetenv("DYLD_INSERT_LIBRARIES"); // this process alone, none it starts
		const Class app = [NSApplication class];
		const Class window = [NSWindow class];
		const SEL set = @selector(setActivationPolicy:);
		BOOL (*const was)(id, SEL, NSApplicationActivationPolicy) = (void *)method_getImplementation(class_getInstanceMethod(app, set));
		put(app, set, ^BOOL(id self, NSApplicationActivationPolicy policy) {
			return was(self, set, NSApplicationActivationPolicyProhibited);
		});
		put(app, @selector(activateIgnoringOtherApps:), ^(id self, BOOL others) {});
		put(app, NSSelectorFromString(@"activate"), ^(id self) {}); // (macOS 14's)
		put([NSRunningApplication class], @selector(activateWithOptions:), ^BOOL(id self, NSUInteger options) {
			return NO;
		});
		// the one way onto the screen: below the desktop's picture, on every space, left out of Mission Control
		const SEL order = @selector(orderWindow:relativeTo:);
		const SEL level = @selector(setLevel:);
		void (*const ordered)(id, SEL, NSWindowOrderingMode, NSInteger) = (void *)method_getImplementation(class_getInstanceMethod(window, order));
		void (*const levelled)(id, SEL, NSWindowLevel) = (void *)method_getImplementation(class_getInstanceMethod(window, level));
		put(window, @selector(makeKeyAndOrderFront:), ^(NSWindow *self, id sender) {
			self.ignoresMouseEvents = YES;
			self.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorStationary | NSWindowCollectionBehaviorIgnoresCycle;
			levelled(self, level, CGWindowLevelForKey(kCGDesktopWindowLevelKey) - 10);
			ordered(self, order, NSWindowAbove, 0);
		});
		put(window, level, ^(id self, NSWindowLevel to) {});
		put(window, order, ^(id self, NSWindowOrderingMode mode, NSInteger other) {});
		put(window, @selector(orderFront:), ^(id self, id sender) {});
		put(window, @selector(orderBack:), ^(id self, id sender) {});
		put(window, @selector(orderFrontRegardless), ^(id self) {});
		put(window, @selector(makeKeyWindow), ^(id self) {});
		// (the host minimizes its window while a compile ends: Stage 197)
		put(window, @selector(miniaturize:), ^(id self, id sender) {});
		put(window, @selector(toggleFullScreen:), ^(id self, id sender) {});
		// the process not slowed as one nobody looks at (App Nap)
		awake = [[NSProcessInfo processInfo] beginActivityWithOptions:NSActivityUserInitiated | NSActivityLatencyCritical
		                                                       reason:@"a run timed or pictured on the GPU"];
	}
}

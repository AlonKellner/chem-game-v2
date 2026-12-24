// (Stage 516, docs/TDD_516_QUIET_WINDOWS.md) Loaded into a Godot that a tool runs on the GPU (tools/quiet_godot.py): its
// window is made and never put on the screen, and the application is none a person can switch to (no Dock icon, no menu
// bar) and never comes to the front. The frames are the same: they are drawn to the host's own 1920 x 1080 viewport,
// and to the window's own picture as ever.
//
// That picture is drawn to textures kept here, not to the window system's (Unseen): macOS gives a window nobody sees
// (left off the screen, clear, below the desktop's picture, or wholly behind another application's) its next texture
// 120 times a second and no more, whatever vsync says, and a mark faster than that was timed at 8.33 ms a frame.
#import <AppKit/AppKit.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#import <objc/runtime.h>

static void put(Class of, SEL what, id block) {
	Method method = class_getInstanceMethod(of, what);
	if (method != NULL) {
		class_replaceMethod(of, what, imp_implementationWithBlock(block), method_getTypeEncoding(method));
	}
}

// What a layer gives to draw the window's next picture to, its presenting nothing.
@interface Unseen : NSObject <CAMetalDrawable>
@property(nonatomic, strong) id<MTLTexture> texture;
@property(nonatomic, unsafe_unretained) CAMetalLayer *layer;
@property(nonatomic) CFTimeInterval presentedTime;
@property(nonatomic) NSUInteger drawableID;
@end
@implementation Unseen
- (void)present {
}
- (void)presentAtTime:(CFTimeInterval)time {
}
- (void)presentAfterMinimumDuration:(CFTimeInterval)duration {
}
- (void)addPresentedHandler:(MTLDrawablePresentedHandler)block {
	block(self);
}
- (void)addPresentScheduledHandler:(void (^)(id<MTLDrawable>))block { // (what a command buffer's presentDrawable: calls)
	if (block != nil) {
		block(self);
	}
}
@end

static const NSUInteger IN_TURN = 3; // as many as a layer has
static const char KEPT = 0;          // a layer's own, by this address

static id<CAMetalDrawable> next_of(CAMetalLayer *layer) {
	@synchronized(layer) {
		NSMutableArray<Unseen *> *kept = objc_getAssociatedObject(layer, &KEPT);
		const NSUInteger wide = MAX(1, (NSUInteger)layer.drawableSize.width), high = MAX(1, (NSUInteger)layer.drawableSize.height);
		id<MTLTexture> last = kept.lastObject.texture;
		if (last == nil || last.width != wide || last.height != high || last.pixelFormat != layer.pixelFormat) {
			MTLTextureDescriptor *as = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:layer.pixelFormat width:wide height:high mipmapped:NO];
			as.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
			as.storageMode = MTLStorageModePrivate;
			kept = [NSMutableArray array];
			for (NSUInteger i = 0; i < IN_TURN; ++i) {
				Unseen *one = [Unseen new];
				one.texture = [layer.device newTextureWithDescriptor:as];
				one.layer = layer;
				one.drawableID = i;
				[kept addObject:one];
			}
			objc_setAssociatedObject(layer, &KEPT, kept, OBJC_ASSOCIATION_RETAIN);
		}
		Unseen *one = kept.firstObject;
		[kept removeObjectAtIndex:0];
		[kept addObject:one];
		one.presentedTime = CACurrentMediaTime();
		return one;
	}
}

static id<NSObject> awake; // (kept: let go, the activity ends)

// (Stage 1211, docs/TDD_1211_SHOWN_BEHIND.md; the user, 2026-12-24: "I don't want routine tests which pop up windows into
// focus") QUIET_GODOT_SHOWN=1 (GPU_WINDOW=1): the window on the screen as it is, drawn and presented as a player's, but
// behind every other and never key, the application never bringing itself to the front: the person at the machine
// keeps their work and its focus; one who wants it clicks it (its Dock icon)
static void shown_behind(void) {
	const Class app = [NSApplication class];
	const Class window = [NSWindow class];
	put(app, @selector(activateIgnoringOtherApps:), ^(id self, BOOL others) {});
	put(app, NSSelectorFromString(@"activate"), ^(id self) {});
	put([NSRunningApplication class], @selector(activateWithOptions:), ^BOOL(id self, NSUInteger options) {
		return NO;
	});
	const SEL back = @selector(orderBack:);
	void (*const to_back)(id, SEL, id) = (void *)method_getImplementation(class_getInstanceMethod(window, back));
	put(window, @selector(makeKeyAndOrderFront:), ^(id self, id sender) {
		to_back(self, back, sender);
	});
	put(window, @selector(orderFront:), ^(id self, id sender) {
		to_back(self, back, sender);
	});
	put(window, @selector(orderFrontRegardless), ^(id self) {
		to_back(self, back, nil);
	});
	put(window, @selector(makeKeyWindow), ^(id self) {});
}

__attribute__((constructor)) static void quiet(void) {
	@autoreleasepool {
		unsetenv("DYLD_INSERT_LIBRARIES"); // this process alone, none it starts
		const char *shown = getenv("QUIET_GODOT_SHOWN");
		if (shown != NULL && shown[0] == '1') {
			unsetenv("QUIET_GODOT_SHOWN");
			shown_behind();
			return;
		}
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
		// every way onto the screen, and into the Dock (the host minimizes its window while a compile ends: Stage 197)
		put(window, @selector(makeKeyAndOrderFront:), ^(id self, id sender) {});
		put(window, @selector(orderFront:), ^(id self, id sender) {});
		put(window, @selector(orderBack:), ^(id self, id sender) {});
		put(window, @selector(orderFrontRegardless), ^(id self) {});
		put(window, @selector(orderWindow:relativeTo:), ^(id self, NSWindowOrderingMode mode, NSInteger other) {});
		put(window, @selector(makeKeyWindow), ^(id self) {});
		put(window, @selector(miniaturize:), ^(id self, id sender) {});
		put(window, @selector(toggleFullScreen:), ^(id self, id sender) {});
		// drawn as if it were seen, at no one's pace, the process not slowed as one nobody looks at (App Nap)
		put(window, @selector(occlusionState), ^NSWindowOcclusionState(id self) {
			return NSWindowOcclusionStateVisible;
		});
		// (Stage 559) QUIET_GODOT_PACED=1: the window system's own textures, handed out 120 times a second and no more: a run
		// that waits for a display as a player's does
		const char *paced = getenv("QUIET_GODOT_PACED");
		if (paced == NULL || paced[0] != '1') {
			put([CAMetalLayer class], @selector(nextDrawable), ^id<CAMetalDrawable>(CAMetalLayer *self) {
				return next_of(self);
			});
		}
		awake = [[NSProcessInfo processInfo] beginActivityWithOptions:NSActivityUserInitiated | NSActivityLatencyCritical
		                                                       reason:@"a run timed or pictured on the GPU"];
	}
}

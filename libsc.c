#import <Foundation/Foundation.h>
#import <ScreenCaptureKit/ScreenCaptureKit.h>
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <dispatch/dispatch.h>
#include <stdio.h>

static bool save_jpeg(CGImageRef image, const char *path) {
    bool ok = false;
    CFURLRef url = CFURLCreateFromFileSystemRepresentation(
        kCFAllocatorDefault, (const UInt8 *)path, (CFIndex)strlen(path), false);
    if (url == NULL) {
        return false;
    }

    CGImageDestinationRef destination = CGImageDestinationCreateWithURL(
        url, CFSTR("public.jpeg"), 1, NULL);
    CFRelease(url);
    if (destination == NULL) {
        return false;
    }

    CGImageDestinationAddImage(destination, image, NULL);
    ok = CGImageDestinationFinalize(destination);
    CFRelease(destination);
    return ok;
}

static CGImageRef capture_main_display_image(NSError **out_error) {
    dispatch_semaphore_t semaphore = dispatch_semaphore_create(0);
    __block CGImageRef captured = NULL;
    __block NSError *capture_error = nil;

    [SCShareableContent getShareableContentWithCompletionHandler:^(
                            SCShareableContent *content, NSError *error) {
        if (error != nil) {
            capture_error = error;
            dispatch_semaphore_signal(semaphore);
            return;
        }

        SCDisplay *target_display = nil;
        CGDirectDisplayID main_display_id = CGMainDisplayID();
        for (SCDisplay *display in content.displays) {
            if (display.displayID == main_display_id) {
                target_display = display;
                break;
            }
        }
        if (target_display == nil) {
            target_display = content.displays.firstObject;
        }
        if (target_display == nil) {
            capture_error = [NSError errorWithDomain:@"libsc"
                                                code:1
                                            userInfo:@{
                                                NSLocalizedDescriptionKey:
                                                    @"No shareable display found"
                                            }];
            dispatch_semaphore_signal(semaphore);
            return;
        }

        SCContentFilter *filter =
            [[SCContentFilter alloc] initWithDisplay:target_display
                                    excludingWindows:@[]];
        if (@available(macOS 14.2, *)) {
            filter.includeMenuBar = YES;
        }

        SCStreamConfiguration *config = [[SCStreamConfiguration alloc] init];
        config.width = (size_t)target_display.width;
        config.height = (size_t)target_display.height;
        config.showsCursor = NO;

        [SCScreenshotManager captureImageWithFilter:filter
                                      configuration:config
                                  completionHandler:^(CGImageRef image,
                                                      NSError *image_error) {
            if (image_error != nil) {
                capture_error = image_error;
            } else if (image != NULL) {
                captured = CGImageRetain(image);
            } else {
                capture_error = [NSError
                    errorWithDomain:@"libsc"
                               code:2
                           userInfo:@{
                               NSLocalizedDescriptionKey:
                                   @"ScreenCaptureKit returned no image"
                           }];
            }
            dispatch_semaphore_signal(semaphore);
        }];
    }];

    dispatch_semaphore_wait(semaphore, DISPATCH_TIME_FOREVER);
    if (out_error != NULL) {
        *out_error = capture_error;
    }
    return captured;
}

void screenshot(void) {
    @autoreleasepool {
        NSError *error = nil;
        CGImageRef image = capture_main_display_image(&error);
        if (image == NULL) {
            fprintf(stderr, "native screenshot failed: %s\n",
                    error.localizedDescription.UTF8String);
            return;
        }

        if (!save_jpeg(image, "libsc.jpg")) {
            fprintf(stderr, "failed to save libsc.jpg\n");
            CGImageRelease(image);
            return;
        }

        CGImageRelease(image);
        printf("screenshot\n");
    }
}

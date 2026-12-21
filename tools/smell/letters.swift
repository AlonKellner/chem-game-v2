// Stage 619: the words a person could read in pictures, by macOS's own text recognition (Vision). Each argument
// a picture's file; a line a picture: its file, then each string read with its confidence, tab-separated.
// Run by smell/learned.py's `letters` (swift tools/smell/letters.swift a.png b.png ...).
import Foundation
import Vision
import AppKit

for path in CommandLine.arguments.dropFirst() {
	var found: [String] = []
	if let image = NSImage(contentsOfFile: path), let cg = image.cgImage(forProposedRect: nil, context: nil, hints: nil) {
		let request = VNRecognizeTextRequest()
		request.recognitionLevel = .accurate
		request.usesLanguageCorrection = false
		let handler = VNImageRequestHandler(cgImage: cg, options: [:])
		try? handler.perform([request])
		for seen in request.results ?? [] {
			if let best = seen.topCandidates(1).first {
				found.append("\(best.string)\t\(String(format: "%.2f", best.confidence))")
			}
		}
	}
	print(([path] + found).joined(separator: "\t"))
}

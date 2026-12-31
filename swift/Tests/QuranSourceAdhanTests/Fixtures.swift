import Foundation
import Testing

func fixtureRows(_ file: String, columns: Int) throws -> [[Substring]] {
    // The manifest and shared fixtures belong to the repository root.
    let root = URL(fileURLWithPath: #filePath)
        .deletingLastPathComponent().deletingLastPathComponent()
        .deletingLastPathComponent().deletingLastPathComponent()
    let fixture = root.appendingPathComponent("test-fixtures").appendingPathComponent(file)
    let lines = try String(contentsOf: fixture, encoding: .utf8).split(whereSeparator: \.isNewline)
    try #require(lines.count > 1, "Missing fixture rows in \(file)")
    return try lines.dropFirst().map { line in
        let fields = line.split(separator: ",", omittingEmptySubsequences: false)
        try #require(fields.count == columns, "Wrong column count in \(file): \(line)")
        return fields
    }
}

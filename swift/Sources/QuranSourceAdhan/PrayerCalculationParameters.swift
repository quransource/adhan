import QsaSolarEngine

/// Offsets in whole minutes, applied after calculating the astronomical events.
public struct PrayerAdjustments: Sendable {
    public var fajr: Int
    public var sunrise: Int
    public var dhuhr: Int
    public var asr: Int
    public var maghrib: Int
    public var isha: Int

    public init(fajr: Int = 0, sunrise: Int = 0, dhuhr: Int = 0,
                asr: Int = 0, maghrib: Int = 0, isha: Int = 0) {
        self.fajr = fajr
        self.sunrise = sunrise
        self.dhuhr = dhuhr
        self.asr = asr
        self.maghrib = maghrib
        self.isha = isha
    }
}

public enum HighLatitudeRule: Int32, Sendable {
    case middleOfTheNight, seventhOfTheNight, twilightAngle

    /// Recommends one seventh of the night beyond 48 degrees latitude.
    public static func recommended(latitude: Double) -> Self {
        abs(latitude) > 48 ? .seventhOfTheNight : .middleOfTheNight
    }
}

public enum PolarCircleResolution: Int32, Sendable {
    case unresolved, aqrabBalad, aqrabYaum
}

public enum PrayerRounding: Int32, Sendable {
    case nearest, up, none
}

public enum Shafaq: Int32, Sendable {
    case general, ahmer, abyad
}

/// Height above the eastern and western horizons, in meters.
public struct HorizonElevation: Sendable {
    public var sunriseMeters: Double
    public var sunsetMeters: Double

    public init(sunriseMeters: Double = 0, sunsetMeters: Double = 0) {
        self.sunriseMeters = sunriseMeters
        self.sunsetMeters = sunsetMeters
    }

    public init(meters: Double) {
        self.init(sunriseMeters: meters, sunsetMeters: meters)
    }
}

/// Editable settings for twilight angles, offsets, and high-latitude rules.
public struct PrayerCalculationParameters: Sendable {
    public var method: PrayerCalculationMethod?
    public var fajrAngle: Double
    public var ishaAngle: Double
    public var ishaInterval: Int
    public var maghribAngle: Double?
    public var madhab: PrayerMadhab = .hanafi
    public var elevationFromHorizon = HorizonElevation()
    public var adjustments = PrayerAdjustments()
    public var methodAdjustments = PrayerAdjustments()
    public var highLatitudeRule: HighLatitudeRule = .middleOfTheNight
    public var polarCircleResolution: PolarCircleResolution = .unresolved
    public var rounding: PrayerRounding = .nearest
    public var shafaq: Shafaq = .general

    /// Returns the fractions of the night used to limit Fajr and Isha.
    public func nightPortions() -> (fajr: Double, isha: Double) {
        switch highLatitudeRule {
        case .middleOfTheNight: (0.5, 0.5)
        case .seventhOfTheNight: (1.0 / 7, 1.0 / 7)
        case .twilightAngle: (fajrAngle / 60, ishaAngle / 60)
        }
    }

    /// Creates custom settings with dawn and dusk angles in degrees.
    public init(fajrAngle: Double, ishaAngle: Double, ishaInterval: Int = 0, maghribAngle: Double? = nil) {
        self.fajrAngle = fajrAngle
        self.ishaAngle = ishaAngle
        self.ishaInterval = ishaInterval
        self.maghribAngle = maghribAngle
    }
}

extension PrayerCalculationMethod {
    /// Builds editable calculation parameters for this preset.
    public func parameters(madhab: PrayerMadhab = .hanafi) -> PrayerCalculationParameters {
        let id = switch self {
        case .muslimWorldLeague: QSA_PRESET_MUSLIM_WORLD_LEAGUE
        case .egyptian: QSA_PRESET_EGYPTIAN
        case .karachi: QSA_PRESET_KARACHI
        case .ummAlQura: QSA_PRESET_UMM_AL_QURA
        case .dubai: QSA_PRESET_DUBAI
        case .moonsightingCommittee: QSA_PRESET_MOONSIGHTING_COMMITTEE
        case .northAmerica: QSA_PRESET_NORTH_AMERICA
        case .kuwait: QSA_PRESET_KUWAIT
        case .qatar: QSA_PRESET_QATAR
        case .singapore: QSA_PRESET_SINGAPORE
        case .tehran: QSA_PRESET_TEHRAN
        case .turkey: QSA_PRESET_TURKEY
        }
        var preset = QsaSolarSettings()
        let found = qsa_engine_preset(Int32(id), &preset)
        precondition(found == 1, "Unknown native calculation preset")
        let offsets = preset.adjustments
        var result = PrayerCalculationParameters(
            fajrAngle: preset.fajr_angle, ishaAngle: preset.isha_angle,
            ishaInterval: Int(preset.isha_interval),
            maghribAngle: preset.maghrib_angle == 0 ? nil : preset.maghrib_angle
        )
        result.method = self
        result.madhab = madhab
        result.methodAdjustments = PrayerAdjustments(
            fajr: Int(offsets.0), sunrise: Int(offsets.1), dhuhr: Int(offsets.2),
            asr: Int(offsets.3), maghrib: Int(offsets.4), isha: Int(offsets.5)
        )
        guard let rounding = PrayerRounding(rawValue: preset.rounding) else {
            preconditionFailure("Unknown preset rounding")
        }
        result.rounding = rounding
        return result
    }
}

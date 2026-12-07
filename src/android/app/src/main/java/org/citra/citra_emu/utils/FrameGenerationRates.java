package org.citra.citra_emu.utils;

import java.util.ArrayList;
import java.util.List;

/** Exact integer frame-generation rates for a fixed-refresh display. */
public final class FrameGenerationRates {
    private FrameGenerationRates() {}

    public static List<Integer> multipliers(int source, int refresh) {
        List<Integer> result = new ArrayList<>();
        if (source <= 0 || refresh <= 0) return result;
        for (int multiplier = 2; multiplier <= 8; multiplier++) {
            long output = (long) source * multiplier;
            if (output <= refresh && refresh % output == 0) result.add(multiplier);
        }
        return result;
    }
}

package org.lineageos.ctwo.energy;

import android.service.quicksettings.Tile;
import android.service.quicksettings.TileService;

public class EnergyTile extends TileService {
    private Energy energy() {
        return (Energy) getApplication();
    }

    private final Runnable redraw = this::render;

    @Override
    public void onStartListening() {
        energy().listeners.remove(redraw);
        energy().listeners.add(redraw);
        render();
    }

    @Override
    public void onStopListening() {
        energy().listeners.remove(redraw);
    }

    @Override
    public void onClick() {
        if (android.os.UserHandle.myUserId() != 0) return;
        if (isLocked()) unlockAndRun(this::advance);
        else advance();
    }

    private void advance() {
        energy().choose((energy().active + 1) % 3);
    }

    private void render() {
        Tile t = getQsTile();
        if (t == null) return;
        if (android.os.UserHandle.myUserId() != 0) {
            t.setState(Tile.STATE_UNAVAILABLE);
            t.updateTile();
            return;
        }
        int mode = energy().active;
        t.setState(mode == 0 ? Tile.STATE_INACTIVE : Tile.STATE_ACTIVE);
        t.setLabel(getString(R.string.tile));
        t.setSubtitle(getString(Energy.NAMES[mode]));
        t.setStateDescription(getString(Energy.NAMES[mode]));
        t.setContentDescription(getString(R.string.profile) + ", " + getString(Energy.NAMES[mode]));
        t.updateTile();
    }
}

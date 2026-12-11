// SPDX-License-Identifier: GPL-2.0-or-later
package org.regenesis.console;
/** Private :doom process isolates native engine failures from the launcher. */
public final class DoomActivity extends MainActivity {
    @Override protected boolean isDoom(){return true;}
}

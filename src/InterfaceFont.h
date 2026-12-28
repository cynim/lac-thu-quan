#pragma once

class GfxRenderer;

// Interface faces kept on the card, read once at startup:
//   /.fonts-ui/Regular.ttf   required
//   /.fonts-ui/Bold.ttf      optional
// Without them the built-in Bitter stays. Characters a card face lacks still come
// from Bitter. Call after the built-in interface fonts are registered.
void loadCardInterfaceFont(GfxRenderer& renderer, bool nativeUiFaces);

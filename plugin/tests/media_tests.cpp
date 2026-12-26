// Clinamen — tests of the background image. Part of clinamen_plugin_tests. Everything here waits for other threads: it goes in steps, with the message loop.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "field_tests.h"
#include "PluginEditor.h"

using namespace juce;
using namespace clinamen;

namespace
{
/** An app with its window, and what it says. */
struct Bench : Model::Listener
{
    Bench()
    {
        proc.prepareToPlay (48000, 512);
        editor.setSize (1280, 990);
        model.addListener (this);
    }
    ~Bench() override { model.removeListener (this); }
    void toast (const String& s, bool isError) override { last = s; error = isError; }
    template <class C> C& card() { for (auto* c : editor.getPanel().stack.getCards()) if (auto* p = dynamic_cast<C*> (c)) return *p; std::abort(); }
    /** The colour of the field at a place with nothing on it, 0..1. */
    Colour seen (float x, float y)
    {
        auto& f = editor.getField();
        const auto shot = f.createComponentSnapshot (f.getLocalBounds(), true, 1.0f);
        return shot.getPixelAt (roundToInt (x * (float) f.getWidth()), roundToInt (y * (float) f.getHeight()));
    }
    ClinamenProcessor proc;
    ClinamenEditor editor { proc };
    Model& model = proc.model;
    String last;
    bool error = false;
};

struct Media
{
    File folder;
    std::unique_ptr<Bench> app, other;
    MemoryBlock state;
    int step = 0, waited = 0;
};
std::unique_ptr<Media> media;

/** Left half of one colour, right half of another. */
MemoryBlock png (Colour left, Colour right)
{
    Image image (Image::RGB, 400, 100, true);
    {
        Graphics g (image);
        g.fillAll (left);
        g.setColour (right);
        g.fillRect (200, 0, 200, 100);
    }
    MemoryOutputStream out;
    PNGImageFormat().writeImageToStream (image, out);
    return out.getMemoryBlock();
}

bool like (Colour a, Colour b) { return std::abs (a.getRed() - b.getRed()) + std::abs (a.getGreen() - b.getGreen()) + std::abs (a.getBlue() - b.getBlue()) < 9; }

/** One step: false until what it waits for has come. */
bool imageStep (const Check& check, Media& t, int step)
{
    auto& a = *t.app;
    auto& m = a.model;
    auto& card = a.card<SettingsCard>();
    const auto score = t.folder.getChildFile ("score.png");
    switch (step)
    {
        case 0:
        {
            check (! m.hasImage() && card.imageBtn.getButtonText() == "Load Image" && ! card.imageDelete.isVisible() && ! card.amount.slider.isVisible(), "without an image SETTINGS shows only Load Image");
            m.setSand (false);
            m.setGuides (false);
            score.replaceWithData (png (Colours::black, Colours::red).getData(), png (Colours::black, Colours::red).getSize());
            t.folder.getChildFile ("bad.png").replaceWithText ("this is not a picture");
            const StringArray dropped { score.getFullPathName() };
            check (a.editor.isInterestedInFileDrag (dropped) && ! a.editor.isInterestedInFileDrag ({ "/x/notes.txt" }), "the window takes images");
            a.editor.filesDropped (dropped, 480, 480);
            return true;
        }
        case 1:
        {
            if (! m.hasImage()) return false;
            check (a.last == "Background image: score.png" && ! a.error && card.imageBtn.getButtonText() == "score.png" && card.imageDelete.isVisible() && card.amount.slider.isVisible() && card.fit.sw.isVisible(),
                   "one that is dropped is the background, and SETTINGS shows its name, Amount and Fit");
            check (like (a.seen (0.05f, 0.95f), Colours::white.interpolatedWith (Colours::black, 0.35f)) && ! m.isFieldDark(), "at 35 % over the colour");
            m.setImageAmount (1);
            check (like (a.seen (0.05f, 0.95f), Colours::black) && like (a.seen (0.95f, 0.95f), Colours::red) && m.isFieldDark(), "at 100 % only the image, and the field is dark");
            check (like (a.seen (0.3f, 0.95f), Colours::black) && like (a.seen (0.7f, 0.95f), Colours::red), "Stretch: whole");
            m.setImageCrop (true);
            check (like (a.seen (0.05f, 0.95f), Colours::black) && card.fit.sw.isVisible(), "Crop: it fills the field");
            const auto now = m.toSessionJson()["image"];
            check (now["path"].toString() == score.getFullPathName() && now["name"].toString() == "score.png" && ! now.hasProperty ("data") && now["fit"].toString() == "crop" && exactlyEqual ((double) now["amount"], 1.0),
                   "a session links it");
            const auto list = m.getListXml();
            m.setImageAmount (0.5f);
            check (m.getListXml() == list && list.contains ("score.png"), "Amount does not make the list of the state again");
            a.proc.getStateInformation (t.state);
            m.loadImage (t.folder.getChildFile ("bad.png"));
            a.last = {};
            return true;
        }
        case 2:
        {
            if (a.last.isEmpty()) return false;
            check (a.error && a.last.contains ("bad.png") && m.imageName() == "score.png" && m.getImage().picture.ok(), "one that cannot be read: an error in red, and the other stays");
            t.other = std::make_unique<Bench>();
            t.other->proc.setStateInformation (t.state.getData(), (int) t.state.getSize());
            return true;
        }
        case 3:
        {
            auto& b = t.other->model;
            if (! b.getImage().picture.ok()) return false;
            check (b.imageName() == "score.png" && approximatelyEqual (b.getImage().amount, 0.5f) && b.getImage().crop, "the plugin's state brings it back, with its Amount and Fit");
            const auto serial = b.getImage().serial;
            t.other->proc.setStateInformation (t.state.getData(), (int) t.state.getSize());
            check (b.getImage().serial == serial, "the same one again is not read again");
            // moved together with its session
            const auto away = t.folder.getChildFile ("away");
            away.createDirectory();
            away.getChildFile ("mine.json").replaceWithText (JSON::toString (m.toSessionJson()));
            score.moveFileTo (away.getChildFile ("score.png"));
            check (b.applySessionJson (JSON::parse (away.getChildFile ("mine.json")), away.getChildFile ("mine.json")), "a session that moved with its image");
            return true;
        }
        case 4:
        {
            auto& b = t.other->model;
            if (! b.getImage().picture.ok()) return false;
            check (b.toSessionJson()["image"]["path"].toString() == t.folder.getChildFile ("away/score.png").getFullPathName(), "finds it there, and saves the new path");
            // nowhere
            t.other->proc.setStateInformation (t.state.getData(), (int) t.state.getSize());
            check (! b.getImage().picture.ok() && t.other->error && t.other->last == "Background image not found: score.png" && ! b.isFieldDark(), "not found: the plain colour, and it is told: " + t.other->last);
            check (b.toSessionJson()["image"]["path"].toString() == score.getFullPathName(), "saved again, the link is not lost");
            // from the web: a copy inside
            const auto bytes = png (Colours::blue, Colours::blue);
            auto o = std::make_unique<DynamicObject>();
            o->setProperty ("name", "web.png");
            o->setProperty ("amount", 1);
            o->setProperty ("fit", "stretch");
            o->setProperty ("data", "data:image/png;base64," + Base64::toBase64 (bytes.getData(), bytes.getSize()));
            b.setImage (var (o.release()), {});
            b.setSand (false);
            b.setGuides (false);
            return true;
        }
        case 5:
        {
            auto& b = t.other->model;
            if (! b.getImage().picture.ok()) return false;
            check (like (t.other->seen (0.05f, 0.95f), Colours::blue), "the copy inside a session of the web is seen");
            check (b.toSessionJson()["image"]["data"].toString().startsWith ("data:image/png;base64,") && ! b.toSessionJson()["image"].hasProperty ("path"), "and kept when it is saved again");
            b.selectSession (0);
            check (b.hasImage(), "a preset leaves it");
            b.loadImage (t.folder.getChildFile ("away/score.png"));
            b.newSession();
            check (! b.hasImage(), "a new session does not");
            t.waited = 0;
            return true;
        }
        case 6:
            if (++t.waited < 20) return false;
            check (! t.other->model.hasImage(), "nor does one that was still being read come back");
            card.imageDelete.onClick();
            check (! m.hasImage() && a.last == "Background image removed" && ! card.amount.slider.isVisible() && like (a.seen (0.05f, 0.95f), Colours::white), "the cross removes it");
            t.other.reset();
            return true;
        default: return true;
    }
}
constexpr int IMAGE_STEPS = 7;
} // namespace

void mediaTests()
{
    media = std::make_unique<Media>();
    media->folder = File::createTempFile ("clinamen-media");
    media->folder.createDirectory();
    media->app = std::make_unique<Bench>();
}

bool mediaTestsDone (const Check& check)
{
    auto& t = *media;
    if (t.step < IMAGE_STEPS) { if (imageStep (check, t, t.step)) ++t.step; return false; }
    t.app.reset();
    t.folder.deleteRecursively();
    media.reset();
    return true;
}

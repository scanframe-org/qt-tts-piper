#pragma once
#include "TextToSpeechSynthesizer.h"
#include "AudioStream.h"
#include <QAudioSink>
#include <QMediaDevices>
#include <QSettings>
#include <QtTextToSpeech/QTextToSpeechEngine>

namespace sf
{

/**
 * @brief Implementation of a text-to-speech engine using the Piper library and Qt's QTextToSpeechEngine.
 */
class TextToSpeechEngine : public QTextToSpeechEngine
{
		Q_OBJECT

	public:
		/// @brief Default constructor.
		explicit TextToSpeechEngine(const QVariantMap& parameters, QObject* parent = nullptr);

		/// @brief Overridden from base class.
		~TextToSpeechEngine() override;

		/// @brief Overridden from base class.
		QList<QLocale> availableLocales() const override;

		/// @brief Overridden from base class.
		QList<QVoice> availableVoices() const override;

		/// @brief Overridden from base class.
		void say(const QString& text) override;

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
		/// @brief Overridden from base class.
		void synthesize(const QString& text) override;
#endif

		/// @brief Overridden from base class.
		void stop(QTextToSpeech::BoundaryHint boundaryHint) override;

		/// @brief Overridden from base class.
		void pause(QTextToSpeech::BoundaryHint boundaryHint) override;

		/// @brief Overridden from base class.
		void resume() override;

		/// @brief Overridden from base class.
		double rate() const override;

		/// @brief Overridden from base class.
		bool setRate(double rate) override;

		/// @brief Overridden from base class.
		double pitch() const override;

		/// @brief Overridden from base class.
		bool setPitch(double pitch) override;

		/// @brief Overridden from base class.
		QLocale locale() const override;

		/// @brief Overridden from base class.
		bool setLocale(const QLocale& locale) override;

		/// @brief Overridden from base class.
		double volume() const override;

		/// @brief Overridden from base class.
		bool setVolume(double volume) override;

		/// @brief Overridden from base class.
		QVoice voice() const override;

		/// @brief Overridden from base class.
		bool setVoice(const QVoice& voice) override;

		/// @brief Overridden from base class.
		QTextToSpeech::State state() const override;

		/// @brief Overridden from base class.
		QTextToSpeech::ErrorReason errorReason() const override;

		/// @brief Overridden from base class.
		QString errorString() const override;

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
		/// @brief Overridden from base class.
		QTextToSpeech::Capabilities capabilities() const override;
#endif

	private:
		/// @brief Handle synthesized buffers.
		void handleQueued();

		/// @brief triggers a status update signal when the state actually changes.
		void updateState(QTextToSpeech::State new_state);

		/// @brief Updates the settings according to the existing passed voice index.
		bool updateVoice(qsizetype idx);

		/// @brief Gets the audio sink instance pointer.
		QAudioSink* getAudioSink();

		/// @brief Sends the raw buffer to the caller.
		void sendBuffer(const QByteArray& audio_data);

		/// @brief Plays the raw buffer to the default audio device.
		void playBuffer(const QByteArray& audio_data);

		/// @brief Handles the state changes of the audio sink and starts a queued buffer to play.
		void AudioSinkStateChange(QAudio::State state);

		/// @brief Gets the model and gender from the file name.
		QPair<QString, QVoice::Gender> getModelGenderFromFilename(const QString& filename, int speaker_id);

		/**
		 * @brief Converts a Qt rate (-1.0 to 1.0) to a speaking speed factor.
		 * @param rate The normalized rate from QTextToSpeech.
		 * @param minFactor The multiplier for the slowest speed (default 0.5x).
		 * @param maxFactor The multiplier for the fastest speed (default 2.0x).
		 * @return A double representing the speed multiplier.
		 */
		static float convertRateToFactor(double rate, double minFactor = 0.5, double maxFactor = 2.0);

		/// @brief Optional model settings for adding speaker gender info from a model filename and speaker index.
		QSettings _settings;
		/// Current state of the engine.
		QTextToSpeech::State _state;
		/// Last error reason.
		QTextToSpeech::ErrorReason _errorReason;
		/// Last error reason string.
		QString _errorString;
		/// Holds the directory of this plugin.
		QDir _dirPlugin;
		/// Holds the directory of models.
		QDir _dirModels;
		/// Holds the directory location of 'espeak_ng_data'.
		QDir _dirEspeakNgData;

		/// Holds the selected locale, voice, volume, and audio format.
		struct
		{
				/// Holds the selected locale.
				QLocale locale{};
				/// Holds the selected voice index where -1 is not selected.
				int voice{-1};
				/// Holds the audio format.
				QAudioFormat audioFormat{};
				/// Holds the volume set.
				double volume{1.0};
		} _selected;

		/// Holds the list of available locales.
		QList<QLocale> _locales;
		/// Holds the list of available voices.
		QList<QVoice> _voices;
		/// Holds the rate of speaking in a range from -1.0 to 1.0.
		double _rate{0.0};
		/// Type to pass to the voice.
		typedef QPair<QString, int> FileSpeaker;
		/// Holds the audio device.
		QMediaDevices _mediaDevices;
		/// Holds the audio device.
		QAudioDevice _audioDevice;
		/// Instance to play the synthesized audio buffer.
		QAudioSink* _audioSink;
		/// Buffer instance to pass to the QAudioSink instance.
		AudioStream* _stream;
		/// @brief Guards against multiple concurrent audio playback attempts in the text-to-speech engine.
		bool _playSentry;
		/// @brief Worker thread doing the heavy work for text-to-speech synthesis.
		TextToSpeechSynthesizer _worker;
};

}// namespace sf
